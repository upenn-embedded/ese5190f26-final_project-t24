/* Comment this out to disable prints and save space */
#define BLYNK_PRINT Serial

/* Fill-in your Template ID (only if using Blynk.Cloud) */
#define BLYNK_TEMPLATE_ID "TMPL2y7CS-_i1"
#define BLYNK_TEMPLATE_NAME "ESE 5190 Final"
#define BLYNK_AUTH_TOKEN "A1UfEOTKrBGWrmMFBOsJToQPVCjvALfr"

// Your WiFi credentials.
// Set password to "" for open networks.
#define MY_SSID                     "iPhone (114)" // FILL THIS OUT
#define MY_PASSWORD                 "12345678" // FILL THIS OUT

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

#define STATUS_PIN 18

// You should get Auth Token in the Blynk App.
// Go to the Project Settings (nut icon).
char auth[] = BLYNK_AUTH_TOKEN;

BlynkTimer timer;
float emgValue = 0;

void blynkSend()
{
  Blynk.virtualWrite(V0, emgValue);
}

void sendStatus()
{
  bool ok = (WiFi.status() == WL_CONNECTED) && Blynk.connected();
  if (ok == 1) digitalWrite(STATUS_PIN, LOW);
  else digitalWrite(STATUS_PIN, HIGH);
}


void setup() {

  pinMode(STATUS_PIN, OUTPUT);
  digitalWrite(STATUS_PIN, HIGH);

  Serial.begin(115200);  
  Serial1.begin(9600, SERIAL_8N2, 38, 39);
  Blynk.begin(BLYNK_AUTH_TOKEN, MY_SSID, MY_PASSWORD);

  timer.setInterval(100L, blynkSend);
  timer.setInterval(500L, sendStatus);

}


void loop() {
  // send data only when you recieve data
  while (Serial1.available() > 0) { 
    String line = Serial1.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      emgValue = line.toFloat();
      Serial.println(emgValue);
    }
  }
  Blynk.run();

  timer.run();

}
