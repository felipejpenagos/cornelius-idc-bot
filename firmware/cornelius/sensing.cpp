// sensing.cpp - see sensing.h
#include "sensing.h"
#include "config.h"
#include "leds.h"

float usToInches(long microseconds) {
  // sound travels ~1 inch per 74 us; divide by 2 because it goes out AND back
  return microseconds / US_PER_INCH / 2;
}

float pingInches() {
  // trigger: a clean 5 us HIGH pulse (our input to the sensor)
  pinMode(PIN_PING, OUTPUT);
  digitalWrite(PIN_PING, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_PING, HIGH);
  delayMicroseconds(5);
  digitalWrite(PIN_PING, LOW);

  // echo: the sensor's output; pulse width = round-trip travel time
  pinMode(PIN_PING, INPUT);
  long duration = pulseIn(PIN_PING, HIGH, PING_TIMEOUT_US);

  if (duration == 0) return PING_NO_ECHO_IN;  // timed out: nothing nearby
  return usToInches(duration);
}

bool senseObjectAtHash(int hashNumber) {
  float inches = pingInches();
  bool present = (inches <= OBJECT_DISTANCE_IN);

  Serial.print(present ? "true" : "false");
  Serial.print(" at hash ");
  Serial.print(hashNumber);
  Serial.print(" (");
  Serial.print(inches);
  Serial.println(" in)");

  if (present) setExtLED(false, true, false);  // green = object present
  else         setExtLED(true, false, false);  // red   = object absent
  delay(250);
  extOff();

  return present;
}
