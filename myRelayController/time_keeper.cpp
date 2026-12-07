#include "time_keeper.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_sntp.h>
#include <sys/time.h>
#include <time.h>
#include "config.h"
#include "setup_portal.h"

static_assert(NO_INTERNET_HOUR >= 0 && NO_INTERNET_HOUR <= 23, "config.h: NO_INTERNET_HOUR is 0..23");
static_assert(NO_INTERNET_MINUTE >= 0 && NO_INTERNET_MINUTE <= 59, "config.h: NO_INTERNET_MINUTE is 0..59");

enum ClockState { CLOCK_UNKNOWN, CLOCK_NO_INTERNET, CLOCK_INTERNET };
static ClockState clockState = CLOCK_UNKNOWN;

static const unsigned long ASK_AGAIN_MS = 10000;

static volatile bool gotInternetTime = false;   // set when a time server answered
static bool wasOnPhone = false;
static unsigned long askedAt = 0;

// Called by the ESP32's internet-time (SNTP) code when it has set the clock.
static void onInternetTime(struct timeval*) { gotInternetTime = true; }

// No internet: the clock runs as if it had been 12:00 at power-on.
static void startNoInternetClock() {
  struct tm start = {};
  start.tm_year = 2000 - 1900;   // the date does not matter, only the time of day
  start.tm_mday = 1;
  start.tm_hour = NO_INTERNET_HOUR;
  start.tm_min  = NO_INTERNET_MINUTE;
  start.tm_sec  = (int)(millis() / 1000);   // + the seconds since power-on
  start.tm_isdst = -1;
  struct timeval now = {mktime(&start), 0};
  settimeofday(&now, nullptr);
  clockState = CLOCK_NO_INTERNET;
  Serial.printf("No internet time: the clock runs as if it was %02d:%02d at power-on\n",
                NO_INTERNET_HOUR, NO_INTERNET_MINUTE);
}

void timeBegin() {
  setenv("TZ", TIME_ZONE, 1);
  tzset();
  sntp_set_time_sync_notification_cb(onInternetTime);
}

void timeLoop() {
  if (gotInternetTime) {
    gotInternetTime = false;
    clockState = CLOCK_INTERNET;
    int h, m, s;
    timeNow(h, m, s);
    Serial.printf("Internet time: %02d:%02d:%02d\n", h, m, s);
  }

  // On the phone's hotspot and no time yet: ask a time server, and ask
  // again every 10 s (in case the phone's mobile data comes on later).
  bool onPhone = (WiFi.status() == WL_CONNECTED);
  if (onPhone && clockState == CLOCK_UNKNOWN && (!wasOnPhone || millis() - askedAt >= ASK_AGAIN_MS)) {
    if (!wasOnPhone) Serial.printf("Asking %s for the time\n", TIME_SERVER_1);
    else Serial.println("No answer from the time server yet (mobile data on?), asking again");
    askedAt = millis();
    configTzTime(TIME_ZONE, TIME_SERVER_1, TIME_SERVER_2);
  }
  wasOnPhone = onPhone;

  // Setup time over (WiFi off) and still no internet time: start at 12:00.
  if (clockState == CLOCK_UNKNOWN && !portalIsOpen()) startNoInternetClock();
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
