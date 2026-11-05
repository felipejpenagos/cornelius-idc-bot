// main.cpp - runs a sketch (setup + loop) against a scripted IDC run.
//
//   cornelius_sim <scenario>           readable summary of the run
//   cornelius_sim <scenario> --trace   every hardware event with timestamps
//   cornelius_sim --list               available scenarios
#include <stdio.h>
#include <string.h>
#include "mock/Arduino.h"
#include "mock/SoftwareSerial.h"
#include "mock/scenario.h"

void setup();
void loop();
extern bool done;   // defined by the sketch

static bool show(const std::string& e) {
  return e.find("SERIAL ") != std::string::npos || e.find("XBEE rx") != std::string::npos ||
         e.find("XBEE tx") != std::string::npos || e.find("detach") != std::string::npos;
}

int main(int argc, char** argv) {
  if (argc < 2 || !strcmp(argv[1], "--list")) {
    for (const auto& s : allScenarios()) printf("%-14s %s\n", s.name.c_str(), s.description.c_str());
    return argc < 2;
  }
  bool trace = argc > 2 && !strcmp(argv[2], "--trace");
  for (const auto& s : allScenarios())
    if (s.name == argv[1]) sim::scenario = &s;
  if (!sim::scenario) { fprintf(stderr, "unknown scenario '%s' (try --list)\n", argv[1]); return 2; }

  setup();
  long iterations = 0;
  while (!done && iterations++ < 1000000) loop();
  uint64_t end = sim::now_us + 2500000;          // watch the LCD keep-alive for 2.5 s
  while (sim::now_us < end && iterations++ < 5000000) loop();

  if (trace) {
    for (const auto& e : sim::log) puts(e.c_str());
    return 0;
  }
  printf("scenario : %s\n%s\n\n", sim::scenario->name.c_str(), sim::scenario->description.c_str());
  for (const auto& e : sim::log) if (show(e)) puts(e.c_str());
  printf("\nfinished : %s after %.2f s simulated\n", done ? "yes" : "NO", sim::now_us / 1e6);
  printf("LCD      : |%s|\n", sim::lcdLine.c_str());
  return done ? 0 : 1;
}
