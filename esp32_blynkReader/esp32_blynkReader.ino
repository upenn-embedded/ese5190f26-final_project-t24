/* Fill-in your Template ID (only if using Blynk.Cloud) */
#define BLYNK_TEMPLATE_ID "TMPL2u1mn6XGN"
#define BLYNK_TEMPLATE_NAME "GripGuru"

#include "secrets.h"      // BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASSWORD
#include <WiFi.h>
#include <WiFiClient.h>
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
  if (WiFi.status() == WL_CONNECTED) {
    if (Blynk.connected()) {
      Blynk.run();
    } else if (millis() - lastConnectAttempt >= 5000UL) {
      lastConnectAttempt = millis();
      Blynk.connect(250);           // short retry; serial receive remains priority
    }
  }
  timer.run();
}
