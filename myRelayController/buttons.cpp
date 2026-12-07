#include "buttons.h"

#include <Arduino.h>
#include "config.h"
#include "relays.h"

static_assert(sizeof(BUTTON_PINS) / sizeof(BUTTON_PINS[0]) == RELAY_COUNT,
              "config.h: BUTTON_PINS needs 4 pins");

// A button contact bounces for a few ms; it must be steady this long.
static const unsigned long STEADY_MS = 40;

static bool pressed[RELAY_COUNT];        // steady state
static bool reading[RELAY_COUNT];        // last raw reading
static unsigned long changedAt[RELAY_COUNT];

static bool isDown(int n) { return digitalRead(BUTTON_PINS[n]) == LOW; }  // LOW = pressed

void buttonsBegin() {
  for (int n = 0; n < RELAY_COUNT; n++) {
    pinMode(BUTTON_PINS[n], INPUT_PULLUP);
  }
  delay(5);  // let the pull-ups settle
  for (int n = 0; n < RELAY_COUNT; n++) {
    // A button held down at power-on does nothing until it is released.
    pressed[n] = reading[n] = isDown(n);
    changedAt[n] = millis();
  }
}

void buttonsLoop() {
  unsigned long now = millis();
  for (int n = 0; n < RELAY_COUNT; n++) {
    bool down = isDown(n);
    if (down != reading[n]) {       // changed: wait until it is steady
      reading[n] = down;
      changedAt[n] = now;
    }
    if (down != pressed[n] && now - changedAt[n] >= STEADY_MS) {
      pressed[n] = down;
      if (down) relayToggle(n, "button");
    }
  }
}
