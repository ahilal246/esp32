// ============================================================
//  Setup time  -  you do not need to edit this file.
//
//  For SETUP_SECONDS after power-on (or until Done is pressed) the
//  ESP32 joins your phone's hotspot (config.h) and shows the setup
//  page there, at the address on the OLED. Then its WiFi is off.
//
//    portalBegin();          call once in setup()
//    portalLoop();           call always in loop()
//    portalIsOpen();         true during the setup time
//    portalOnPhone();        true while it is on the phone's hotspot
//    portalSecondsPassed();  seconds since power-on, 0..SETUP_SECONDS
//    portalJustSaved();      true for 3 s after Done
// ============================================================
#pragma once

void portalBegin();
void portalLoop();

bool portalIsOpen();
bool portalOnPhone();
unsigned long portalSecondsPassed();
bool portalJustSaved();
