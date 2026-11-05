#pragma once
#include "Arduino.h"
// Parallax serial LCD stand-in: logs every byte and keeps a rendered copy
// of line 1 in sim::lcdLine so the simulator can show what the LCD says.
class SoftwareSerial : public Print {
 public:
  SoftwareSerial(int rx, int tx) : tx_(tx) { (void)rx; }
  void begin(unsigned long baud) { sim::event("LCD begin baud=%lu tx=%d", baud, tx_); }
  size_t write(uint8_t b) override;
  using Print::write;
 private:
  int tx_;
};
namespace sim { extern std::string lcdLine; extern int lcdCursor; }
