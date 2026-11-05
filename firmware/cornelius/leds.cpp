// leds.cpp - see leds.h
#include "leds.h"
#include "config.h"

void ledsBegin() {
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_B, OUTPUT);

  pinMode(PIN_EXT_R, OUTPUT);
  pinMode(PIN_EXT_G, OUTPUT);
  pinMode(PIN_EXT_B, OUTPUT);

  onboardOff();
  extOff();
}

void setOnboardLED(int red, int green, int blue) {
  analogWrite(PIN_LED_R, red);
  analogWrite(PIN_LED_G, green);
  analogWrite(PIN_LED_B, blue);
}

void onboardOff() { setOnboardLED(255, 255, 255); }

void setExtLED(bool red, bool green, bool blue) {
  if (EXT_COMMON_ANODE) { red = !red; green = !green; blue = !blue; }
  digitalWrite(PIN_EXT_R, red);
  digitalWrite(PIN_EXT_G, green);
  digitalWrite(PIN_EXT_B, blue);
}

void extOff() { setExtLED(false, false, false); }
