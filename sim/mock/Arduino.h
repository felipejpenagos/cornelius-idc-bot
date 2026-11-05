// Minimal host-side stand-in for the Arduino core, for simulation and tests.
// Every hardware call is recorded with a virtual timestamp in sim::log so a
// whole run can be replayed, inspected, or diffed against another build.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string>
#include <vector>

typedef uint8_t byte;
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define DEC 10

namespace sim {
extern uint64_t now_us;                 // virtual clock
extern std::vector<std::string> log;    // every hardware event, in order
void event(const char* fmt, ...);
}

void pinMode(int pin, int mode);
void digitalWrite(int pin, int value);
int  digitalRead(int pin);
void analogWrite(int pin, int value);
void delay(unsigned long ms);
void delayMicroseconds(unsigned int us);
unsigned long millis();
unsigned long micros();
unsigned long pulseIn(int pin, int state, unsigned long timeout = 1000000UL);

class Print {
 public:
  virtual ~Print() {}
  virtual size_t write(uint8_t b) = 0;
  size_t print(const char* s)        { size_t n = 0; while (*s) n += write((uint8_t)*s++); return n; }
  size_t print(char c)               { return write((uint8_t)c); }
  size_t print(int v, int = DEC)     { return printNum((long)v); }
  size_t print(unsigned v, int = DEC){ return printNum((long)v); }
  size_t print(long v, int = DEC)    { return printNum(v); }
  size_t print(unsigned long v, int = DEC) { return printNum((long)v); }
  size_t print(double v, int digits = 2);
  size_t println()                   { return print("\r\n"); }
  template <typename T> size_t println(T v) { size_t n = print(v); return n + println(); }
 private:
  size_t printNum(long v);
};

class HardwareSerial : public Print {
 public:
  explicit HardwareSerial(const char* name) : name_(name) {}
  void begin(unsigned long baud);
  int available();
  int read();
  size_t write(uint8_t b) override;
  using Print::write;
 private:
  const char* name_;
  std::string line_;
};

extern HardwareSerial Serial;   // USB serial monitor
extern HardwareSerial Serial2;  // XBee
