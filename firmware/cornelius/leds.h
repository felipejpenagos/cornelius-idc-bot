// leds.h - onboard + external RGB status LEDs.
//
// Color code used during a run:
//   onboard, at each hash : purple, green, blue, red, white (hash 1-5)
//   onboard white flash   : a message was received over XBee
//   external green / red  : object present / absent at this hash
//   external blue         : transmitting over XBee
#pragma once
#include <Arduino.h>

void ledsBegin();

// Onboard LED is common-anode: 0 = fully on, 255 = off.
void setOnboardLED(int red, int green, int blue);
void onboardOff();

// External LED: true = that color on (polarity handled via EXT_COMMON_ANODE).
void setExtLED(bool red, bool green, bool blue);
void extOff();
