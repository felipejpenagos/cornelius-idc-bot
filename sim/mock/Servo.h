#pragma once
#include "Arduino.h"
class Servo {
 public:
  uint8_t attach(int pin) { pin_ = pin; sim::event("SERVO attach pin=%d", pin); return 1; }
  void detach() { sim::event("SERVO detach pin=%d", pin_); pin_ = -1; }
  bool attached() { return pin_ >= 0; }
  void writeMicroseconds(int us) { sim::event("SERVO pin=%d us=%d", pin_, us); }
 private:
  int pin_ = -1;
};
