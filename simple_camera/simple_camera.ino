// ============================================================
//  Simple camera: shows the ESP32-CAM picture full screen on your
//  phone, and nothing else. Settings are in config.h
//
//  Arduino IDE: Tools > Board > AI Thinker ESP32-CAM
// ============================================================
#include "camera.h"
#include "wifi_setup.h"
#include "web_server.h"

#define FLASH_LED   4   // big white LED on the front
#define RED_LED    33   // small red LED on the back (it lights when the pin is LOW)

void setup() {
  // All LEDs off, first thing
  pinMode(FLASH_LED, OUTPUT);
  digitalWrite(FLASH_LED, LOW);
  pinMode(RED_LED, OUTPUT);
  digitalWrite(RED_LED, HIGH);

  Serial.begin(115200);
  Serial.println();

  if (!cameraBegin()) {
    Serial.println("Restarting in 5 seconds...");
    delay(5000);
    ESP.restart();
  }

  wifiBegin();        // joins your phone's hotspot (config.h)
  webServerBegin();   // the page you open on the phone
}

void loop() {
  wifiLoop();         // reconnects if the hotspot was off for a while
  delay(1000);
}
