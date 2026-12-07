// ============================================================
//  Clock  -  you do not need to edit this file.
//
//    timeBegin();          call once in setup(), after portalBegin()
//    timeLoop();           call always in loop()
//    timeNow(h, m, s);     the current time; false while not known yet
//    timeFromInternet();   true  = time came from the internet
//                          false = no internet, clock started at 12:00
//    timeUpdating();       true while it is reading the internet time
//
//  Right after power-on it joins your home WiFi (config.h), reads the
//  time from the internet and switches that WiFi off again. If that
//  does not work within 30 s, the clock starts at 12:00 instead.
//  It reads the time again every TIME_UPDATE_HOURS, or every
//  NO_INTERNET_RETRY_MINUTES while it has no internet time.
// ============================================================
#pragma once

void timeBegin();
void timeLoop();

bool timeNow(int& hour, int& minute, int& second);
bool timeFromInternet();
bool timeUpdating();
