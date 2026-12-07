// ============================================================
//  Setup website  -  you do not need to edit this file.
//
//    portalBegin();          call once in setup(): switches on the
//                            ESP32's own WiFi and the website
//    portalLoop();           call always in loop()
//    portalIsOpen();         true during the setup time
//    portalSecondsPassed();  0 .. SETUP_SECONDS, for the screen
//    portalJustSaved();      true for 3 s after Done was pressed
//
//  The website and its WiFi close after SETUP_SECONDS, or right
//  after Done was pressed (1.5 s later, so the "Saved" answer still
//  reaches the phone). Name and password are in config.h
// ============================================================
#pragma once

void portalBegin();
void portalLoop();

bool portalIsOpen();
unsigned long portalSecondsPassed();
bool portalJustSaved();
