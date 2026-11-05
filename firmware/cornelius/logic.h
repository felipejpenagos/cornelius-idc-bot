// logic.h - the bot's "brain": pure decision logic with no hardware calls.
//
// Nothing in here touches a pin, a timer or a serial port, so the same
// file compiles for the Arduino *and* for the host-side unit tests in
// /tests. Everything that decides *what* the bot does lives here; the
// other modules only decide *how* to do it.
#pragma once

// ---------- Line following ----------

// Packs the three QTI readings into one number, left = MSB:
//   state = 4*L + 2*C + R   where 1 = light surface, 0 = dark (line).
// 0 (DDD) means all three sensors see dark: we are on a hash mark.
int qtiState(bool leftLight, bool centerLight, bool rightLight);

// Maps a QTI state to wheel commands (servo pulse widths in us).
// Returns false when the state needs no new command (state 0 is the
// hash mark, which the main loop handles itself).
bool lineCommand(int state, int* leftUs, int* rightUs);

// ---------- XBee protocol ----------
// Every message is ONE byte whose value is a two-digit number:
//   tens digit = group + 4, ones digit = payload.
//   outer groups 1-4 send their dino count: 50-54, 60-64, 70-74, 80-84
//   we (group 5) send our chosen path:      91-95

// Decodes one received byte. Returns true and fills group (1-4) and
// dinos if the byte came from an outer group; false otherwise.
bool decodeCount(int value, int* group, int* dinos);

// The byte we transmit to announce our chosen path (e.g. path 3 -> 93).
int encodePath(int path);

// ---------- Strategy ----------

// Chooses the exit path (1-5).
//   counts[i]  : dino count reported for path i+1, or -1 if never received
//   blocked[i] : true if our PING saw an object at hash i+1 (path closed);
//                blocked[4] is the tunnels (path 5)
// Rules, in priority order:
//   1. an open path 1-4 with fewer than 3 dinos  -> the one with the fewest
//   2. else, if the tunnels are open             -> path 5
//   3. else, the open path 1-4 with the fewest dinos (3+, we get eaten)
//   4. nothing open at all                       -> path 5 as a fallback
// Ties go to the lowest path number.
int chooseExitPath(const int counts[4], const bool blocked[5]);

// Picks the celebration for a chosen path:
//   'D' song       - path 5 (the tunnels)
//   'B' light show - path 1-4 with fewer than 3 dinos
//   'C' dance      - path 1-4 with 3+ dinos (being eaten)
char chooseCelebration(int path, const int counts[4]);
