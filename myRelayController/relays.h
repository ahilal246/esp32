// ============================================================
//  Relays and their ON/OFF times  -  you do not need to edit this file.
//
//    relaysBegin();          call first in setup(): all relays OFF
//    relaysLoop();           call always in loop(): switches each relay
//                            ON at its ON-Time and OFF at its OFF-Time
//    relayToggle(n);         flip relay n (0..3) ON <-> OFF
//    relayIsOn(n);           true if relay n is ON
//    relayGetTimes(n);       ON/OFF times of relay n
//    relaysSetTimes(times);  save new times for all 4 relays (Done button)
//    relaysHaveTimes();      false until times were saved the first time
//    relayHasTimer(n);       false if ON-Time == OFF-Time (no timer)
//    relayNextSwitch(...);   the next ON or OFF moment, for the screen
//
//  The times are saved in the ESP32's flash, so they are still there
//  after a power cut. Pins are in config.h
// ============================================================
#pragma once

#include <Arduino.h>

#define RELAY_COUNT 4

struct RelayTimes {
  uint8_t onHour;     // relay switches ON at onHour:onMinute
  uint8_t onMinute;
  uint8_t offHour;    // and OFF at offHour:offMinute
  uint8_t offMinute;
};

void relaysBegin();
void relaysLoop();

void relayToggle(int n, const char* why);
bool relayIsOn(int n);

RelayTimes relayGetTimes(int n);
bool relaysSetTimes(const RelayTimes times[RELAY_COUNT]);  // false if saving failed
bool relaysHaveTimes();
bool relayHasTimer(int n);

// Next scheduled switch after now. False if the clock is not known yet
// or no relay has a timer.
bool relayNextSwitch(int& relay, bool& turnsOn, int& hour, int& minute);
