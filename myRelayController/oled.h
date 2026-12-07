// ============================================================
//  OLED screen (SSD1306, 128x64)  -  you do not need to edit this file.
//
//    oledBegin();   call once in setup()
//    oledLoop();    call always in loop(): redraws the screen
//
//  During setup it counts 0..200 s and shows the phone hotspot it
//  looks for and the address of the setup page. After that it shows
//  the clock, the next ON/OFF time and the 4 relays.
//  Needs the "Adafruit SSD1306" library (Library Manager).
// ============================================================
#pragma once

void oledBegin();
void oledLoop();
