// drive.cpp - see drive.h
#include "drive.h"
#include <Servo.h>
#include "config.h"
#include "logic.h"

static Servo servoLeft;
static Servo servoRight;

void driveBegin() {
  servoLeft.attach(PIN_SERVO_LEFT);
  servoRight.attach(PIN_SERVO_RIGHT);
}

void drive(int leftUs, int rightUs) {
  servoLeft.writeMicroseconds(leftUs);
  servoRight.writeMicroseconds(rightUs);
}

void driveStop() { drive(SERVO_STOP, SERVO_STOP); }

void driveForwardFor(unsigned long ms) {
  drive(SERVO_FWD_L, SERVO_FWD_R);
  delay(ms);
  driveStop();
}

void driveReverseFor(unsigned long ms) {
  drive(SERVO_REV_L, SERVO_REV_R);
  delay(ms);
  driveStop();
}

void driveEnsureAttached() {
  if (!servoLeft.attached())  servoLeft.attach(PIN_SERVO_LEFT);
  if (!servoRight.attached()) servoRight.attach(PIN_SERVO_RIGHT);
}

void driveDetach() {
  servoLeft.detach();
  servoRight.detach();
}

// Charge the QTI's capacitor, then time how long it takes to discharge.
// A dark surface reflects less IR, so the discharge takes longer.
long qtiRcTime(int pin) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, HIGH);
  delay(1);
  pinMode(pin, INPUT);
  digitalWrite(pin, LOW);
  long time = micros();
  while (digitalRead(pin));
  time = micros() - time;
  return time;
}

int readLineState() {
  int left   = qtiRcTime(PIN_QTI_LEFT);
  int center = qtiRcTime(PIN_QTI_CENTER);
  int right  = qtiRcTime(PIN_QTI_RIGHT);
  return qtiState(left   <= QTI_DARK_THRESHOLD_US,
                  center <= QTI_DARK_THRESHOLD_US,
                  right  <= QTI_DARK_THRESHOLD_US);
}
