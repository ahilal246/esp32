#include "relays.h"

#include <Preferences.h>
#include <driver/gpio.h>
#include "config.h"
#include "time_keeper.h"

static_assert(sizeof(RELAY_PINS) / sizeof(RELAY_PINS[0]) == RELAY_COUNT,
              "config.h: RELAY_PINS needs 4 pins");

static RelayTimes times[RELAY_COUNT];   // all 0:00 / 0:00 = no timer
static bool haveTimes = false;          // true once Done was pressed
static bool isOn[RELAY_COUNT];
static bool timerSaysOn[RELAY_COUNT];   // what each timer wanted the last time we looked
static bool timersRunning = false;      // false until the clock is known

// ---- Pins ---------------------------------------------------

static int pinLevel(bool on) {
  if (RELAY_ON_WHEN_LOW) return on ? LOW : HIGH;
  return on ? HIGH : LOW;
}

static void setRelay(int n, bool on, const char* why) {
  digitalWrite(RELAY_PINS[n], pinLevel(on));
  if (isOn[n] == on) return;
  isOn[n] = on;
  Serial.printf("Relay %d %s  (%s)\n", n + 1, on ? "ON" : "OFF", why);
}

// ---- Saving the times in flash ------------------------------

static bool validTimes(const RelayTimes& t) {
  return t.onHour < 24 && t.onMinute < 60 && t.offHour < 24 && t.offMinute < 60;
}

static void loadTimes() {
  Preferences flash;
  if (flash.begin("relays", false) && flash.isKey("times") &&
      flash.getBytesLength("times") == sizeof(times)) {
    flash.getBytes("times", times, sizeof(times));
    haveTimes = true;
    for (int n = 0; n < RELAY_COUNT; n++) {
      if (!validTimes(times[n])) haveTimes = false;
    }
  }
  flash.end();

  if (!haveTimes) {
    memset(times, 0, sizeof(times));
    Serial.println("No relay times saved yet - set them on the website");
    return;
  }
  for (int n = 0; n < RELAY_COUNT; n++) {
    Serial.printf("Relay %d: ON %02d:%02d  OFF %02d:%02d\n", n + 1, times[n].onHour,
                  times[n].onMinute, times[n].offHour, times[n].offMinute);
  }
}

// ---- The timer ----------------------------------------------

static int minutesOf(uint8_t hour, uint8_t minute) { return hour * 60 + minute; }

bool relayHasTimer(int n) {
  return minutesOf(times[n].onHour, times[n].onMinute) !=
         minutesOf(times[n].offHour, times[n].offMinute);
}

// Should relay n be ON at this minute of the day (0..1439)?
static bool timerWantsOn(int n, int now) {
  int on  = minutesOf(times[n].onHour, times[n].onMinute);
  int off = minutesOf(times[n].offHour, times[n].offMinute);
  if (on < off) return now >= on && now < off;   // e.g. ON 08:00, OFF 18:00
  if (on > off) return now >= on || now < off;   // e.g. ON 22:00, OFF 06:00 (over midnight)
  return false;                                  // ON == OFF: no timer
}

static bool minuteOfDay(int& now) {
  int hour, minute, second;
  if (!timeNow(hour, minute, second)) return false;
  now = hour * 60 + minute;
  return true;
}

// Put every relay that has a timer into the state its times ask for now.
static void applyTimers(int now, const char* why) {
  timersRunning = true;
  for (int n = 0; n < RELAY_COUNT; n++) {
    timerSaysOn[n] = timerWantsOn(n, now);
    if (relayHasTimer(n)) setRelay(n, timerSaysOn[n], why);
  }
}

// ---- Public functions ---------------------------------------

void relaysBegin() {
  for (int n = 0; n < RELAY_COUNT; n++) {
    // Load the OFF level before the pin becomes an output, so a relay
    // board that switches on LOW does not click ON for a moment.
    gpio_set_level((gpio_num_t)RELAY_PINS[n], pinLevel(false));
    pinMode(RELAY_PINS[n], OUTPUT);
    digitalWrite(RELAY_PINS[n], pinLevel(false));
    isOn[n] = false;
  }
  loadTimes();
}

void relaysLoop() {
  int now;
  if (!minuteOfDay(now)) return;    // clock not known yet: timers wait

  if (!timersRunning) {             // the clock has just become known
    applyTimers(now, "timer");
    return;
  }

  // A timer switches its relay only when its answer changes, which
  // happens at the ON-Time and the OFF-Time. In between, the buttons
  // can flip the relay and it stays that way until the next ON/OFF time.
  for (int n = 0; n < RELAY_COUNT; n++) {
    bool want = timerWantsOn(n, now);
    if (want == timerSaysOn[n]) continue;
    timerSaysOn[n] = want;
    setRelay(n, want, want ? "ON-Time" : "OFF-Time");
  }
}

void relayToggle(int n, const char* why) {
  if (n < 0 || n >= RELAY_COUNT) return;
  setRelay(n, !isOn[n], why);
}

bool relayIsOn(int n) { return n >= 0 && n < RELAY_COUNT && isOn[n]; }

RelayTimes relayGetTimes(int n) { return times[n]; }

bool relaysHaveTimes() { return haveTimes; }

bool relaysSetTimes(const RelayTimes newTimes[RELAY_COUNT]) {
  for (int n = 0; n < RELAY_COUNT; n++) {
    if (!validTimes(newTimes[n])) return false;
  }
  memcpy(times, newTimes, sizeof(times));
  haveTimes = true;

  Preferences flash;
  bool saved = flash.begin("relays", false) &&
               flash.putBytes("times", times, sizeof(times)) == sizeof(times);
  flash.end();
  Serial.println(saved ? "New relay times saved:" : "New relay times could NOT be saved!");
  for (int n = 0; n < RELAY_COUNT; n++) {
    Serial.printf("Relay %d: ON %02d:%02d  OFF %02d:%02d\n", n + 1, times[n].onHour,
                  times[n].onMinute, times[n].offHour, times[n].offMinute);
  }

  // Use the new times right away (if the clock is known already).
  int now;
  if (minuteOfDay(now)) applyTimers(now, "new times");
  return saved;
}

bool relayNextSwitch(int& relay, bool& turnsOn, int& hour, int& minute) {
  int now;
  if (!minuteOfDay(now)) return false;

  int bestWait = 24 * 60 + 1;
  for (int n = 0; n < RELAY_COUNT; n++) {
    if (!relayHasTimer(n)) continue;
    const int switchAt[2] = {minutesOf(times[n].onHour, times[n].onMinute),
                             minutesOf(times[n].offHour, times[n].offMinute)};
    for (int k = 0; k < 2; k++) {       // k = 0: ON-Time, k = 1: OFF-Time
      int wait = (switchAt[k] - now + 24 * 60) % (24 * 60);
      if (wait == 0) wait = 24 * 60;    // this minute's switch has already happened
      if (wait < bestWait) {
        bestWait = wait;
        relay = n;
        turnsOn = (k == 0);
        hour = switchAt[k] / 60;
        minute = switchAt[k] % 60;
      }
    }
  }
  return bestWait <= 24 * 60;
}
