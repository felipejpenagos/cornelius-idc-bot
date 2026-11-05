// logic.cpp - see logic.h. Hardware-free on purpose (unit tested on host).
#include "logic.h"
#include "config.h"

int qtiState(bool leftLight, bool centerLight, bool rightLight) {
  return 4 * leftLight + 2 * centerLight + rightLight;
}

bool lineCommand(int state, int* leftUs, int* rightUs) {
  switch (state) {
    case 1: *leftUs = SERVO_STOP;  *rightUs = SERVO_FWD_R; return true;  // DDL  drift left
    case 2: *leftUs = SERVO_STOP;  *rightUs = SERVO_STOP;  return true;  // DLD  unexpected -> stop
    case 3: *leftUs = SERVO_REV_L; *rightUs = SERVO_FWD_R; return true;  // DLL  pivot left
    case 4: *leftUs = SERVO_FWD_L; *rightUs = SERVO_STOP;  return true;  // LDD  drift right
    case 5: *leftUs = SERVO_FWD_L; *rightUs = SERVO_FWD_R; return true;  // LDL  centered -> forward
    case 6: *leftUs = SERVO_FWD_L; *rightUs = SERVO_REV_R; return true;  // LLD  pivot right
    case 7: *leftUs = SERVO_STOP;  *rightUs = SERVO_STOP;  return true;  // LLL  line lost -> stop
    default: return false;                                               // 0 = hash, handled by caller
  }
}

bool decodeCount(int value, int* group, int* dinos) {
  int d = value % 10;       // ones digit = dino count
  int g = value / 10 - 4;   // tens digit - 4 = group number
  if (g < 1 || g > NUM_OUTER_GROUPS) return false;  // not an outer group (e.g. our own 9x echo)
  *group = g;
  *dinos = d;
  return true;
}

int encodePath(int path) {
  return (OUR_GROUP + 4) * 10 + path;  // group 5 -> 90 + path
}

int chooseExitPath(const int counts[4], const bool blocked[5]) {
  int bestPath = -1;
  int bestCount = 999;

  // 1. a safe, open path 1-4 (fewer than 3 dinos): take the fewest
  for (int i = 0; i < NUM_OUTER_GROUPS; i++) {
    if (!blocked[i] && counts[i] >= 0 && counts[i] < SAFE_DINO_LIMIT && counts[i] < bestCount) {
      bestCount = counts[i];
      bestPath = i + 1;
    }
  }
  if (bestPath != -1) return bestPath;

  // 2. no safe path, but the tunnels are open
  if (!blocked[TUNNEL_PATH - 1]) return TUNNEL_PATH;

  // 3. tunnels blocked too: least-bad open path 1-4 (it has 3+ dinos)
  for (int i = 0; i < NUM_OUTER_GROUPS; i++) {
    if (!blocked[i] && counts[i] >= 0 && counts[i] < bestCount) {
      bestCount = counts[i];
      bestPath = i + 1;
    }
  }

  // 4. nothing open at all: fall back to the tunnels
  return (bestPath == -1) ? TUNNEL_PATH : bestPath;
}

char chooseCelebration(int path, const int counts[4]) {
  if (path == TUNNEL_PATH) return 'D';                     // tunnels -> song
  int dinos = counts[path - 1];
  if (dinos >= 0 && dinos < SAFE_DINO_LIMIT) return 'B';   // safe path -> light show
  return 'C';                                              // 3+ dinos -> dance (eaten)
}
