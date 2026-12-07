// ============================================================
//  myRelayController  -  ESP32-WROOM, 4 relays, SSD1306 OLED
//
//  After power-on, for 200 s (SETUP_SECONDS):
//    - WiFi is on: the ESP32 makes its own WiFi "RelayController"
//    - the OLED counts from 0 s to 200 s
//    - on the website you give an ON-Time and an OFF-Time
//      (hour 0-23, minute 0-59) for Relay 1, 2, 3 and 4
//    - Done saves the times in the ESP32 (they stay after power-off)
//      and ends the 200 s right away
//  All the time:
//    - the clock comes from the internet (your home WiFi, config.h);
//      without internet it starts at 12:00
//    - each relay switches ON at its ON-Time and OFF at its OFF-Time
//    - 4 push buttons toggle the 4 relays
//
//  Settings and pins: config.h      How to use: README.md
// ============================================================
#include "config.h"
#include "relays.h"
#include "buttons.h"
#include "time_keeper.h"
#include "setup_portal.h"
#include "oled.h"

void setup() {
  Serial.begin(115200);
  relaysBegin();    // first, so all relays are OFF straight away
  buttonsBegin();
  oledBegin();
  portalBegin();    // own WiFi + website for SETUP_SECONDS
  timeBegin();      // internet time, or 12:00 without internet
}

void loop() {
  buttonsLoop();    // a press toggles its relay
  portalLoop();     // answers the website, closes it after 200 s or Done
  timeLoop();       // keeps the clock right
  relaysLoop();     // switches relays at their ON and OFF times
  oledLoop();       // redraws the screen
  delay(1);         // a short rest for the processor
}
