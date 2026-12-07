// ============================================================
//  Clock  -  you do not need to edit this file.
//
//    timeBegin();          call once in setup(), after portalBegin()
//    timeLoop();           call always in loop()
//    timeNow(h, m, s);     the current time; false while not known yet
//    timeFromInternet();   true  = time came from the internet
//                          false = no internet, clock started at 12:00
//
//  As soon as the ESP32 is on your phone's hotspot (setup time), it
//  asks a time server on the internet, and again every 10 s until one
//  answers. If the setup time ends without internet time, the clock
//  runs as if it had been 12:00 at power-on.
//  After the setup time the ESP32 keeps the time by itself.
// ============================================================
#pragma once

void timeBegin();
void timeLoop();

bool timeNow(int& hour, int& minute, int& second);
bool timeFromInternet();
