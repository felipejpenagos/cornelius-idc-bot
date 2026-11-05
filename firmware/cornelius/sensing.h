// sensing.h - PING))) ultrasonic object detection.
//
// The PING has a single signal pin. We drive it HIGH for 5 us to fire a
// 40 kHz burst, then switch the pin to input: the sensor holds it HIGH for
// exactly the echo's round-trip time. pulseIn() measures that pulse, and
// we convert time -> distance ourselves (no sensor library).
#pragma once
#include <Arduino.h>

float usToInches(long microseconds);  // round-trip time -> one-way inches
float pingInches();                   // one measurement; 999 if no echo

// Senses at hash `hashNumber` (1-5): returns true if an object is within
// OBJECT_DISTANCE_IN, flashes the external LED green (yes) / red (no),
// and logs the reading to the serial monitor.
bool senseObjectAtHash(int hashNumber);
