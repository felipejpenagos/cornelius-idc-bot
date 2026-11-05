// drive.h - wheel servos and QTI line sensing.
#pragma once
#include <Arduino.h>

void driveBegin();                       // attach both servos
void drive(int leftUs, int rightUs);     // raw pulse widths, 1500 = stop
void driveStop();
void driveForwardFor(unsigned long ms);  // drive straight, then stop
void driveReverseFor(unsigned long ms);
void driveEnsureAttached();              // re-attach if a previous step detached
void driveDetach();                      // stop sending pulses (saves battery)

// Reads all three QTIs and returns the packed state 0-7 (see logic.h).
int readLineState();

// RC-decay time of one QTI in microseconds (darker surface = longer).
long qtiRcTime(int pin);
