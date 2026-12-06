/* Fill-in your Template ID (only if using Blynk.Cloud) */
#define BLYNK_TEMPLATE_ID "TMPL2u1mn6XGN"
#define BLYNK_TEMPLATE_NAME "GripGuru"

#include "secrets.h"      // BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASSWORD
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiUdp.h>
#include <ESPmDNS.h>
#include <BlynkSimpleEsp32.h>
#include <stdio.h>
#include <string.h>
#include <LittleFS.h>

#define STATUS_PIN 18
#define ATMEGA_RX_PIN 38
#define ATMEGA_TX_PIN 39
#define ATMEGA_BAUD 57600

/* Four virtualWrite calls every 500 ms = 8 values/s.
 * A 100-ms update of ALL four channels may trigger Blynk flood limits.
 * FULL-RESOLUTION 100-ms DATA always goes to local CSV Serial logging.
 */
#define BLYNK_SEND_EVERY_MS 500L
#define MAX_LINE 96
#define LOG_PATH "/gripguru_log.txt"

/* LIVE Wi-Fi stream for the laptop dashboard (live/gripguru_live.py).
 * 1. Every 2 s the ESP32 broadcasts "GG_BEACON,gripguru" to UDP port 4211 so the
 *    laptop can find it on the hotspot without typing an IP address.
 * 2. The laptop answers "GG_SUBSCRIBE" to UDP port 4210 and repeats it every 2 s
 *    as a keep-alive.
 * 3. Every valid 100-ms GG packet is then sent (unicast UDP, one line per
 *    datagram) to each subscriber. Nothing is sent when no laptop is listening.
 * UDP may drop an occasional packet (the dashboard counts them from seq).
 * The LittleFS log remains the complete record for analysis.
 */
#define LIVE_HOSTNAME "gripguru"          // also reachable as gripguru.local
#define LIVE_ESP_PORT 4210                // ESP32 listens here for GG_SUBSCRIBE
#define LIVE_LAPTOP_PORT 4211             // laptop listens here for beacon + data
#define LIVE_BEACON_EVERY_MS 2000UL
#define LIVE_SUB_TIMEOUT_MS 10000UL       // drop a laptop silent for 10 s
#define MAX_LIVE_SUBS 3

struct Sample {
  unsigned long seq;
  unsigned long time_ms;
  unsigned int emg_adc;
  long force_dN;
  unsigned int target_dN;
  bool force_valid;
  bool on_target;
  bool hold_done;
};

static Sample latest = {};
static bool haveSample = false;
static bool cloudDirty = false;
static char lineBuf[MAX_LINE];
static size_t lineLen = 0;
static bool lineOverflow = false;
static unsigned long lastConnectAttempt = 0;
static unsigned long lastFlashFlush = 0;
static bool flashReady = false;
static bool flashFull = false;
static File flashLog;
static char commandBuf[24];
static size_t commandLen = 0;
BlynkTimer timer;

struct LiveSub {
  IPAddress ip;
  uint16_t port;
  unsigned long lastSeen;
  bool active;
};
static LiveSub liveSubs[MAX_LIVE_SUBS];
static WiFiUDP liveUdp;
static bool liveNetUp = false;     // live stream started for the current Wi-Fi link
static bool liveUdpReady = false;
static bool mdnsReady = false;
static unsigned long lastBeacon = 0;

static void liveStart() {
  liveNetUp = true;
  liveUdpReady = liveUdp.begin(LIVE_ESP_PORT);
  mdnsReady = MDNS.begin(LIVE_HOSTNAME);
  if (mdnsReady) MDNS.addService("gripguru", "udp", LIVE_ESP_PORT);
  lastBeacon = millis() - LIVE_BEACON_EVERY_MS;   // beacon right away
}

static void liveStop() {
  if (liveUdpReady) liveUdp.stop();
  if (mdnsReady) MDNS.end();
  liveNetUp = liveUdpReady = mdnsReady = false;
  for (int i = 0; i < MAX_LIVE_SUBS; i++) liveSubs[i].active = false;
}

static void liveAddSubscriber(IPAddress ip, uint16_t port) {
  int slot = -1;
  for (int i = 0; i < MAX_LIVE_SUBS && slot < 0; i++)
    if (liveSubs[i].active && liveSubs[i].ip == ip && liveSubs[i].port == port) slot = i;
  for (int i = 0; i < MAX_LIVE_SUBS && slot < 0; i++)
    if (!liveSubs[i].active) slot = i;
  if (slot < 0) {                       // all full: replace the least recently seen
    slot = 0;
    for (int i = 1; i < MAX_LIVE_SUBS; i++)
      if (liveSubs[i].lastSeen < liveSubs[slot].lastSeen) slot = i;
  }
  liveSubs[slot].ip = ip;
  liveSubs[slot].port = port;
  liveSubs[slot].lastSeen = millis();
  liveSubs[slot].active = true;
}

static void liveRemoveSubscriber(IPAddress ip, uint16_t port) {
  for (int i = 0; i < MAX_LIVE_SUBS; i++)
    if (liveSubs[i].active && liveSubs[i].ip == ip && liveSubs[i].port == port)
      liveSubs[i].active = false;
}

/* Handle subscribe requests, expire silent laptops, send the discovery beacon. */
static void livePoll() {
  if (!liveUdpReady) return;
  for (int n = 0; n < 4; n++) {          // a few datagrams per loop, never blocks
    int size = liveUdp.parsePacket();
    if (size <= 0) break;
    char buf[32];
    int len = liveUdp.read(buf, sizeof(buf) - 1);
    buf[len > 0 ? len : 0] = '\0';
    IPAddress ip = liveUdp.remoteIP();
    uint16_t port = liveUdp.remotePort();
    if (strncmp(buf, "GG_SUBSCRIBE", 12) == 0) {
      liveAddSubscriber(ip, port);
      liveUdp.beginPacket(ip, port);
      liveUdp.print("GG_HELLO\n");
      liveUdp.endPacket();
    } else if (strncmp(buf, "GG_UNSUBSCRIBE", 14) == 0) {
      liveRemoveSubscriber(ip, port);
    }
  }
  unsigned long now = millis();
  for (int i = 0; i < MAX_LIVE_SUBS; i++)
    if (liveSubs[i].active && now - liveSubs[i].lastSeen > LIVE_SUB_TIMEOUT_MS)
      liveSubs[i].active = false;
  if (now - lastBeacon >= LIVE_BEACON_EVERY_MS) {
    lastBeacon = now;
    liveUdp.beginPacket(WiFi.broadcastIP(), LIVE_LAPTOP_PORT);
    liveUdp.print("GG_BEACON," LIVE_HOSTNAME "\n");
    liveUdp.endPacket();
  }
}

static void liveSend(const char *line) {
  if (!liveUdpReady) return;
  size_t len = strlen(line);
  for (int i = 0; i < MAX_LIVE_SUBS; i++) {
    if (!liveSubs[i].active) continue;
    liveUdp.beginPacket(liveSubs[i].ip, liveSubs[i].port);
    liveUdp.write((const uint8_t *)line, len);
    liveUdp.write((uint8_t)'\n');
    liveUdp.endPacket();
  }
}

static bool parsePacket(const char *line, Sample &s) {
  unsigned int v = 0, on = 0, done = 0;
  char trailing = '\0';
  int fields = sscanf(line, "GG,%lu,%lu,%u,%ld,%u,%u,%u,%u%c",
                      &s.seq, &s.time_ms, &s.emg_adc, &s.force_dN,
                      &s.target_dN, &v, &on, &done, &trailing);
  if (fields != 8 || s.emg_adc > 1023 || s.target_dN > 1000 ||
      v > 1 || on > 1 || done > 1) return false;
  if ((v == 0 && s.force_dN != -1) || (v == 1 && s.force_dN < 0))
    return false;
  s.force_valid = (v == 1);
  s.on_target = (on == 1);
  s.hold_done = (done == 1);
  if (s.on_target && (!s.force_valid || s.target_dN == 0)) return false;
  return true;
}

static void handleLine(const char *line) {
  Sample s;
  if (!parsePacket(line, s)) return; // Ignore corrupted/incomplete data
  latest = s;
  haveSample = true;
  cloudDirty = true;
  // Lossless relative to received frames if host USB serial is fast enough.
  // For human-contact measurements, use a medically/TA-approved isolated
  // system; PC USB logging is ONLY for electrode-disconnected bench tests.
  Serial.println(line);
  liveSend(line);   // live dashboard over Wi-Fi (no USB cable to the user)
  if (flashReady && !flashFull && flashLog) {
    size_t maxBytes = LittleFS.totalBytes();
    maxBytes = (maxBytes > 8192) ? maxBytes - 8192 : 0;
    if (flashLog.size() + strlen(line) + 2 < maxBytes) {
      flashLog.println(line);
    } else {
      flashFull = true;
      Serial.println("GG_ERROR_FLASH_FULL");
    }
  }
}

static void readAtmega() {
  while (Serial1.available() > 0) {
    char c = (char)Serial1.read();
    if (c == '\r') continue;
    if (c == '\n') {
      if (!lineOverflow && lineLen > 0) {
        lineBuf[lineLen] = '\0';
        handleLine(lineBuf);
      }
      lineLen = 0;
      lineOverflow = false;
    } else if (!lineOverflow) {
      if (lineLen + 1 < sizeof(lineBuf)) {
        lineBuf[lineLen++] = c;
      } else {
        lineLen = 0;
        lineOverflow = true;
      }
    }
  }
}

/* Optional offline commands over ESP32 USB Serial. Disconnect all human
 * electrodes BEFORE attaching the computer's non-isolated USB cable.
 * CLEAR -> start a clean session, DUMP -> read stored packets.
 */
static void handleCommand(const char *cmd) {
  if (!flashReady) {
    Serial.println("GG_ERROR_FLASH_UNAVAILABLE");
    return;
  }
  if (strcmp(cmd, "CLEAR") == 0) {
    if (flashLog) flashLog.close();
    LittleFS.remove(LOG_PATH);
    flashLog = LittleFS.open(LOG_PATH, "a");
    flashFull = false;
    Serial.println(flashLog ? "GG_CLEAR_OK" : "GG_ERROR_OPEN");
  } else if (strcmp(cmd, "DUMP") == 0) {
    if (flashLog) flashLog.close();
    File reader = LittleFS.open(LOG_PATH, "r");
    Serial.println("GG_DUMP_BEGIN");
    if (reader) {
      while (reader.available()) {
        Serial.write((uint8_t)reader.read());
      }
      reader.close();
    }
    Serial.println("GG_DUMP_END");
    flashLog = LittleFS.open(LOG_PATH, "a");
  }
}

static void readCommands() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      commandBuf[commandLen] = '\0';
      handleCommand(commandBuf);
      commandLen = 0;
    } else if (commandLen + 1 < sizeof(commandBuf)) {
      commandBuf[commandLen++] = c;
    } else {
      commandLen = 0;
    }
  }
}

static void blynkSend() {
  if (!haveSample || !cloudDirty || !Blynk.connected()) return;
  cloudDirty = false;
  Blynk.virtualWrite(V0, latest.emg_adc);
  Blynk.virtualWrite(V1, latest.force_valid ? latest.force_dN / 10.0f : -1.0f);
  Blynk.virtualWrite(V2, latest.target_dN / 10.0f);
  Blynk.virtualWrite(V3, latest.on_target ? 1 : 0);
  // The raw CSV also includes force_valid and hold_done.
}

static void statusLight() {
  digitalWrite(STATUS_PIN,
      (WiFi.status() == WL_CONNECTED && Blynk.connected()) ? LOW : HIGH);
}

void setup() {
  pinMode(STATUS_PIN, OUTPUT);
  digitalWrite(STATUS_PIN, HIGH);
  Serial.begin(115200);             // ESP32 to laptop: CSV bench capture
  Serial1.begin(ATMEGA_BAUD, SERIAL_8N1, ATMEGA_RX_PIN, ATMEGA_TX_PIN);

  /* Local, persistent 100-ms record log. LiPo+battery logging does not
   * depend on Blynk or a USB-attached laptop. Check ESP32 flash partition.
   * begin(true) formats LittleFS only if first mount fails.
   */
  flashReady = LittleFS.begin(true);
  if (flashReady) flashLog = LittleFS.open(LOG_PATH, "a");
  if (!flashReady || !flashLog) Serial.println("GG_ERROR_FLASH_UNAVAILABLE");

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(LIVE_HOSTNAME);
  WiFi.setSleep(false);   // lower latency / fewer dropped live packets (uses a bit more battery)
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Blynk.config(BLYNK_AUTH_TOKEN);   // unlike Blynk.begin, not a Wi-Fi blocking wait

  timer.setInterval(BLYNK_SEND_EVERY_MS, blynkSend);
  timer.setInterval(500L, statusLight);
}

void loop() {
  readAtmega();
  readCommands();
  if (flashLog && millis() - lastFlashFlush >= 1000UL) {
    flashLog.flush();
    lastFlashFlush = millis();
  }
  bool wifiUp = (WiFi.status() == WL_CONNECTED);
  if (wifiUp && !liveNetUp) liveStart();
  else if (!wifiUp && liveNetUp) liveStop();
  livePoll();
  if (wifiUp) {
    if (Blynk.connected()) {
      Blynk.run();
    } else if (millis() - lastConnectAttempt >= 5000UL) {
      lastConnectAttempt = millis();
      Blynk.connect(250);           // short retry; serial receive remains priority
    }
  }
  timer.run();
}