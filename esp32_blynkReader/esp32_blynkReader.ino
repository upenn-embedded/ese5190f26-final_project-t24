/* Comment this out to disable prints and save space */
#define BLYNK_PRINT Serial

/* Fill-in your Template ID (only if using Blynk.Cloud) */
#define BLYNK_TEMPLATE_ID "TMPL2_1RI7ZbX"
#define BLYNK_TEMPLATE_NAME "ESE 5190 Lab 4"
#define BLYNK_AUTH_TOKEN "RX2HnxfNlJoWzVjugCReWQwSSEiai22A"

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

int incomingByte = 0;

void myTimer()
{
  Blynk.virtualWrite(V5, incomingByte);
}

void sendStatus()
{
  bool ok = (WiFi.status() == WL_CONNECTED) && Blynk.connected();
  if (ok == 1) digitalWrite(STATUS_PIN, LOW);
  else if (ok == 0) digitalWrite(STATUS_PIN, HIGH);
}


void setup() {

  pinMode(STATUS_PIN, OUTPUT)
  digitalWrite(STATUS_PIN, HIGH)
  Blynk.begin(BLYNK_AUTH_TOKEN, MY_SSID, MY_PASSWORD);

  Serial.begin(9600, SERIAL_8N2, 38, 39);

  timer.setInterval(1000L, myTimer);

}


void loop() {
  // send data only when you recieve data
  if (Serial.available() > 0) incomingByte = Serial.read();

  Blynk.run();

  timer.run();

}
