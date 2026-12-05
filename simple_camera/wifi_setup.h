// ============================================================
//  WiFi: joins your phone's hotspot  -  you do not need to edit
//  this file.
//
//    wifiBegin();   call once in setup(), waits until connected
//    wifiLoop();    call in loop(); reconnects if the hotspot was off
//
//  Hotspot name and password are in config.h
//  (This file is not called "wifi.h" because that clashes with the
//   ESP32's own WiFi.h on Windows and macOS.)
// ============================================================
#pragma once

void wifiBegin();
void wifiLoop();
