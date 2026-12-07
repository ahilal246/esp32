// ============================================================
//  SETTINGS  -  this is the only file you need to change
// ============================================================
#pragma once

#include <Arduino.h>

// ---- 1. Your phone's hotspot -------------------------------
// For SETUP_SECONDS after power-on the ESP32 joins this hotspot.
// Through it the ESP32 gets the time from the internet, and you open
// the setup page on your phone (the address is shown on the OLED).
// The hotspot must use 2.4 GHz: on an iPhone turn on
// "Maximize Compatibility", on Android choose the 2.4 GHz band.
#define PHONE_HOTSPOT_NAME      "your-phone-hotspot"
#define PHONE_HOTSPOT_PASSWORD  "your-hotspot-password"
#define SETUP_SECONDS           200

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

// ---- 3. Pins -----------------------------------------------
// Relay board IN1, IN2, IN3, IN4
static const uint8_t RELAY_PINS[4]  = {32, 33, 25, 26};
// Push buttons: one leg to the pin, the other leg to GND
static const uint8_t BUTTON_PINS[4] = {19, 18, 17, 16};

// Most relay boards switch ON when their IN pin is LOW.
// If your relays are ON when the screen says OFF, set this to false.
// Driving bare relays through NPN transistors? Then set it to false.
#define RELAY_ON_WHEN_LOW  true

// OLED SSD1306 128x64, I2C
#define OLED_SDA      21
#define OLED_SCL      22
#define OLED_ADDRESS  0x3C   // a few screens use 0x3D

// ---- 4. Clock ----------------------------------------------
// No internet time by the end of the setup time? Then the clock runs
// as if it had been this time when the ESP32 was switched on.
#define NO_INTERNET_HOUR    12
#define NO_INTERNET_MINUTE  0
#define TIME_SERVER_1  "pool.ntp.org"
#define TIME_SERVER_2  "time.google.com"
