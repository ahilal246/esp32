// ============================================================
//  Push buttons  -  you do not need to edit this file.
//
//    buttonsBegin();   call once in setup()
//    buttonsLoop();    call always in loop(): every press of button n
//                      flips relay n ON <-> OFF
//
//  Wire each button between its pin (BUTTON_PINS in config.h) and GND.
//  No resistor needed: the ESP32's own pull-up is used.
// ============================================================
#pragma once

void buttonsBegin();
void buttonsLoop();
