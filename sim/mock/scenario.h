// scenario.h - a scripted IDC run for the simulator.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

static const int QTI_PINS[3] = {47, 51, 52};   // left, center, right
static const uint64_t QTI_LIGHT_US = 100;      // fast decay over white mat
static const uint64_t QTI_DARK_US  = 800;      // slow decay over black tape

struct RxByte {
  uint32_t atMs;   // ms after the bot starts listening
  int value;       // the byte another bot sent
};

struct Scenario {
  std::string name;
  std::string description;
  std::vector<int> track;     // QTI state (0-7) seen on each line-sensor sweep
  std::vector<long> pingUs;   // PING echo width at hash 1..5 (0 = no echo)
  std::vector<RxByte> rx;     // what the other four bots transmit
};

const std::vector<Scenario>& allScenarios();

namespace sim {
extern const Scenario* scenario;
}
