#include "time_keeper.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_sntp.h>
#include <sys/time.h>
#include <time.h>
#include "config.h"

static_assert(NO_INTERNET_HOUR >= 0 && NO_INTERNET_HOUR <= 23, "config.h: NO_INTERNET_HOUR is 0..23");
static_assert(NO_INTERNET_MINUTE >= 0 && NO_INTERNET_MINUTE <= 59, "config.h: NO_INTERNET_MINUTE is 0..59");
static_assert(TIME_UPDATE_HOURS >= 0 && TIME_UPDATE_HOURS <= 1000, "config.h: TIME_UPDATE_HOURS is 0..1000");
static_assert(NO_INTERNET_RETRY_MINUTES >= 0 && NO_INTERNET_RETRY_MINUTES <= 60000,
              "config.h: NO_INTERNET_RETRY_MINUTES is 0..60000");

// One try (join the home WiFi + ask a time server) may take this long.
static const unsigned long TRY_MS = 30UL * 1000;

enum ClockState { CLOCK_UNKNOWN, CLOCK_NO_INTERNET, CLOCK_INTERNET };
static ClockState clockState = CLOCK_UNKNOWN;

static volatile bool gotInternetTime = false;   // set when a time server answered
static bool trying = false;                     // a try is running
static bool askedServer = false;                // time server asked during this try
static unsigned long tryStartedAt = 0;
static unsigned long tryEndedAt = 0;

// Called by the ESP32's internet-time (SNTP) code when it has set the clock.
static void onInternetTime(struct timeval*) { gotInternetTime = true; }

static bool haveHomeWifi() { return strlen(WIFI_NAME) > 0; }

static void startTry() {
  Serial.printf("Getting internet time through WiFi \"%s\"...\n", WIFI_NAME);
  trying = true;
  askedServer = false;
  tryStartedAt = millis();
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);   // switches on the home-WiFi part
}

static void endTry() {
  trying = false;
  tryEndedAt = millis();
  // Switch the home-WiFi part off again. The WiFi radio turns off
  // completely once the setup hotspot is off too.
  if (WiFi.getMode() & WIFI_MODE_STA) WiFi.disconnect(true);
}

static void startNoInternetClock() {
  struct tm start = {};
  start.tm_year = 2000 - 1900;   // the date does not matter, only the time of day
  start.tm_mday = 1;
  start.tm_hour = NO_INTERNET_HOUR;
  start.tm_min  = NO_INTERNET_MINUTE;
  start.tm_isdst = -1;
  struct timeval now = {mktime(&start), 0};
  settimeofday(&now, nullptr);
  clockState = CLOCK_NO_INTERNET;
  Serial.printf("No internet time: clock starts at %02d:%02d\n", NO_INTERNET_HOUR, NO_INTERNET_MINUTE);
}

void timeBegin() {
  setenv("TZ", TIME_ZONE, 1);
  tzset();
  sntp_set_time_sync_notification_cb(onInternetTime);
  WiFi.persistent(false);   // do not write the WiFi settings to flash every time

  if (haveHomeWifi()) startTry();
  else startNoInternetClock();
}

void timeLoop() {
  if (gotInternetTime) {
    gotInternetTime = false;
    clockState = CLOCK_INTERNET;
    int h, m, s;
    timeNow(h, m, s);
    Serial.printf("Internet time: %02d:%02d:%02d\n", h, m, s);
    if (trying) endTry();
  }

  if (!trying) {
    // Time for the next try?
    unsigned long wait = (clockState == CLOCK_INTERNET)
                             ? TIME_UPDATE_HOURS * 3600000UL
                             : NO_INTERNET_RETRY_MINUTES * 60000UL;
    if (haveHomeWifi() && wait > 0 && millis() - tryEndedAt >= wait) startTry();
    return;
  }

  // Joined the home WiFi: ask a time server (once per try).
  if (!askedServer && WiFi.status() == WL_CONNECTED) {
    askedServer = true;
    Serial.printf("WiFi \"%s\" joined, asking %s for the time\n", WIFI_NAME, TIME_SERVER_1);
    configTzTime(TIME_ZONE, TIME_SERVER_1, TIME_SERVER_2);
  }

  if (millis() - tryStartedAt >= TRY_MS) {
    Serial.println(askedServer ? "No answer from the time server"
                               : "Could not join the home WiFi (check WIFI_NAME / WIFI_PASSWORD)");
    endTry();
    if (clockState == CLOCK_UNKNOWN) startNoInternetClock();
  }
}

bool timeNow(int& hour, int& minute, int& second) {
  if (clockState == CLOCK_UNKNOWN) return false;
  time_t now = time(nullptr);
  struct tm local;
  localtime_r(&now, &local);
  hour = local.tm_hour;
  minute = local.tm_min;
  second = local.tm_sec;
  return true;
}

bool timeFromInternet() { return clockState == CLOCK_INTERNET; }

bool timeUpdating() { return trying; }
