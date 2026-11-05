// mock.cpp - virtual hardware for the Cornelius simulator.
#include "Arduino.h"
#include "SoftwareSerial.h"
#include "scenario.h"
#include <stdarg.h>
#include <stdio.h>
#include <map>

namespace sim {
uint64_t now_us = 0;
std::vector<std::string> log;
std::string lcdLine;
int lcdCursor = 0;
const Scenario* scenario = nullptr;
int frame = -1;          // index into scenario->track
int pingIndex = 0;
std::map<int, int> mode;
std::map<int, uint64_t> chargeEnd;
bool listening = false;
uint64_t listenStart = 0;
size_t rxNext = 0;

void event(const char* fmt, ...) {
  char body[200];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(body, sizeof body, fmt, ap);
  va_end(ap);
  char line[240];
  snprintf(line, sizeof line, "[%9.3f s] %s", now_us / 1e6, body);
  log.push_back(line);
}

static bool isQti(int pin) { return pin == QTI_PINS[0] || pin == QTI_PINS[1] || pin == QTI_PINS[2]; }

// QTI decay time for `pin` given the current track frame (dark line = slow).
static uint64_t qtiDecay(int pin) {
  int state = (frame >= 0 && frame < (int)scenario->track.size()) ? scenario->track[frame] : 7;
  int bit = (pin == QTI_PINS[0]) ? 4 : (pin == QTI_PINS[1]) ? 2 : 1;
  bool light = state & bit;
  return light ? QTI_LIGHT_US : QTI_DARK_US;
}
}  // namespace sim

using namespace sim;

void pinMode(int pin, int m) {
  if (pin == QTI_PINS[0] && m == OUTPUT) frame++;       // new line-sensor sweep
  if (isQti(pin) && m == INPUT) chargeEnd[pin] = now_us;
  mode[pin] = m;
  if (!isQti(pin)) event("pinMode %d %s", pin, m == OUTPUT ? "OUTPUT" : "INPUT");
}
void digitalWrite(int pin, int v) { if (!isQti(pin)) event("digitalWrite %d %d", pin, v); }
int digitalRead(int pin) {
  now_us += 10;
  if (isQti(pin) && mode[pin] == INPUT) return (now_us - chargeEnd[pin]) < qtiDecay(pin) ? HIGH : LOW;
  return LOW;
}
void analogWrite(int pin, int v) { event("analogWrite %d %d", pin, v); }
void delay(unsigned long ms) { now_us += (uint64_t)ms * 1000; }
void delayMicroseconds(unsigned int us) { now_us += us; }
unsigned long millis() { now_us += 10; return (unsigned long)(now_us / 1000); }
unsigned long micros() { return (unsigned long)now_us; }

unsigned long pulseIn(int pin, int state, unsigned long timeout) {
  long us = pingIndex < (int)scenario->pingUs.size() ? scenario->pingUs[pingIndex] : 0;
  pingIndex++;
  event("pulseIn pin=%d state=%d timeout=%lu -> %ld us", pin, state, timeout, us);
  now_us += us ? us : timeout;
  return (unsigned long)us;
}

size_t Print::print(double v, int digits) {
  char buf[40];
  snprintf(buf, sizeof buf, "%.*f", digits, v);
  return print((const char*)buf);
}
size_t Print::printNum(long v) {
  char buf[24];
  snprintf(buf, sizeof buf, "%ld", v);
  return print((const char*)buf);
}

HardwareSerial Serial("SERIAL");
HardwareSerial Serial2("XBEE");

void HardwareSerial::begin(unsigned long baud) { event("%s begin baud=%lu", name_, baud); }

int HardwareSerial::available() {
  now_us += 50;
  if (this != &Serial2) return 0;
  if (!listening) { listening = true; listenStart = now_us; }
  if (rxNext >= scenario->rx.size()) return 0;
  return now_us >= listenStart + scenario->rx[rxNext].atMs * 1000ULL ? 1 : 0;
}

int HardwareSerial::read() {
  if (this != &Serial2 || !available()) return -1;
  int b = scenario->rx[rxNext++].value;
  event("XBEE rx %d ('%c')", b, (b >= 32 && b < 127) ? b : '?');
  return b;
}

size_t HardwareSerial::write(uint8_t b) {
  if (this == &Serial2) { event("XBEE tx %d ('%c')", b, (b >= 32 && b < 127) ? b : '?'); return 1; }
  if (b == '\n') return 1;
  if (b == '\r') { event("SERIAL %s", line_.c_str()); line_.clear(); return 1; }
  line_ += (char)b;
  return 1;
}

size_t SoftwareSerial::write(uint8_t b) {
  if (b == 12) { lcdLine.assign(16, ' '); lcdCursor = 0; }
  else if (b == 128) lcdCursor = 0;
  if (b >= 32 && b < 127) {
    if (lcdLine.size() < 16) lcdLine.resize(16, ' ');
    if (lcdCursor < 16) lcdLine[lcdCursor++] = (char)b;
    event("LCD '%c'", b);
  } else if (b >= 208 && b <= 232) {
    event("LCD note-byte %d", b);
  } else {
    event("LCD cmd %d", b);
  }
  return 1;
}
