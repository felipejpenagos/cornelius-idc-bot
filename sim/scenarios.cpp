// scenarios.cpp - the runs the simulator knows how to play.
//
// Protocol reminder: an outer group g reporting n dinos sends ONE byte with
// value (g + 4) * 10 + n, e.g. group 3 with 2 dinos -> 72 ('H').
#include "mock/scenario.h"

namespace {

const long OBJECT = 148;   // echo for an object ~1 in away  (blocked path)
const long CLEAR  = 0;     // no echo within the timeout     (open path)

// A plausible stretch of line between hashes: centered, a small drift each
// way, a correction, then the hash itself (DDD = 0).
std::vector<int> fiveHashTrack() {
  std::vector<int> t;
  for (int h = 0; h < 5; h++) {
    for (int s : {5, 5, 4, 5, 1, 3, 5, 6, 5}) t.push_back(s);
    t.push_back(0);
  }
  return t;
}

std::vector<Scenario> build() {
  std::vector<Scenario> v;

  v.push_back({"light_show",
               "Path 2 blocked; counts 3/0/2/1 -> safest open path is 4 (1 dino) -> light show",
               fiveHashTrack(),
               {CLEAR, OBJECT, CLEAR, CLEAR, CLEAR},
               {{300, 53}, {650, 60}, {1200, 72}, {2100, 81}}});

  v.push_back({"tunnels_song",
               "Path 3 blocked, every open path has 3+ dinos, tunnels open -> path 5 -> song",
               fiveHashTrack(),
               {CLEAR, CLEAR, OBJECT, CLEAR, CLEAR},
               {{150, 53}, {400, 64}, {800, 71}, {1000, 83}}});

  v.push_back({"eaten_dance",
               "Path 1 AND the tunnels blocked, counts 3/4/4/3 -> least-bad path 4 -> dance",
               fiveHashTrack(),
               {OBJECT, CLEAR, CLEAR, CLEAR, OBJECT},
               {{100, 53}, {200, 64}, {300, 74}, {400, 83}}});

  v.push_back({"missing_bot",
               "Group 3 never reports, group 1 repeats itself and our own echo (93) is on air: "
               "the 15 s window expires and we decide with what we have -> path 4",
               fiveHashTrack(),
               {CLEAR, CLEAR, CLEAR, CLEAR, CLEAR},
               {{200, 52}, {250, 52}, {500, 61}, {900, 93}, {1300, 80}}});

  return v;
}

}  // namespace

const std::vector<Scenario>& allScenarios() {
  static const std::vector<Scenario> s = build();
  return s;
}
