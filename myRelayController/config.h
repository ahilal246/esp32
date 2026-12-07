// ============================================================
//  SETTINGS  -  this is the only file you need to change
// ============================================================
#pragma once

#include <Arduino.h>

// ---- 1. Your home WiFi (only used to read the time) --------
// The ESP32 gets the clock from the internet through this WiFi.
// No internet? Leave WIFI_NAME as "" and the clock starts at 12:00.
#define WIFI_NAME      "your-wifi-name"
#define WIFI_PASSWORD  "your-wifi-password"

// ---- 2. Your time zone -------------------------------------
// Internet time is UTC; this turns it into your local time.
//   India, Sri Lanka  "IST-5:30"     Pakistan      "PKT-5"
//   Bangladesh        "BDT-6"        Nepal         "NPT-5:45"
//   UAE, Oman         "GST-4"        Saudi Arabia  "AST-3"
//   UK                "GMT0BST,M3.5.0/1,M10.5.0"
//   Central Europe    "CET-1CEST,M3.5.0,M10.5.0/3"
//   US Eastern        "EST5EDT,M3.2.0,M11.1.0"
//   US Pacific        "PST8PDT,M3.2.0,M11.1.0"
// Other places: search the web for "POSIX TZ string" + your city.
#define TIME_ZONE      "UTC0"

// ---- 3. Setup website --------------------------------------
// For SETUP_SECONDS after power-on the ESP32 makes its own WiFi.
// Join it with your phone and the page opens (or go to 192.168.4.1).
#define HOTSPOT_NAME      "RelayController"
#define HOTSPOT_PASSWORD  "relay1234"   // 8 to 63 characters
#define SETUP_SECONDS     200

// ---- 4. Pins -----------------------------------------------
// Relay board IN1, IN2, IN3, IN4
static const uint8_t RELAY_PINS[4]  = {32, 33, 25, 26};
// Push buttons: one leg to the pin, the other leg to GND
static const uint8_t BUTTON_PINS[4] = {19, 18, 17, 16};

// Most relay boards switch ON when their IN pin is LOW.
// If your relays are ON when the screen says OFF, set this to false.
#define RELAY_ON_WHEN_LOW  true

// OLED SSD1306 128x64, I2C
#define OLED_SDA      21
#define OLED_SCL      22
#define OLED_ADDRESS  0x3C   // a few screens use 0x3D

// ---- 5. Clock ----------------------------------------------
// Time the clock starts at when there is no internet.
#define NO_INTERNET_HOUR    12
#define NO_INTERNET_MINUTE  0
// Read the internet time again every TIME_UPDATE_HOURS (0 = only at
// power-on). Without internet it tries every NO_INTERNET_RETRY_MINUTES.
#define TIME_UPDATE_HOURS          24
#define NO_INTERNET_RETRY_MINUTES  10
#define TIME_SERVER_1  "pool.ntp.org"
#define TIME_SERVER_2  "time.google.com"
