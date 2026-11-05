// test_logic.cpp - host-side unit tests for firmware/cornelius/logic.cpp.
//
// Build & run:  make -C sim test
//
// Besides hand-picked cases, chooseExitPath() is checked against an
// independent, literal reading of the course rules for EVERY possible
// input: 6^4 count combinations (-1..4) x 2^5 blocked patterns = 41,472.
#include <stdio.h>
#include "logic.h"

static int failures = 0, checks = 0;
#define CHECK_EQ(actual, expected, what)                                          \
  do {                                                                            \
    ++checks;                                                                     \
    long a_ = (long)(actual), e_ = (long)(expected);                              \
    if (a_ != e_) {                                                               \
      ++failures;                                                                 \
      printf("  FAIL %s: got %ld, expected %ld  (%s:%d)\n", what, a_, e_, __FILE__, __LINE__); \
    }                                                                             \
  } while (0)

// ---- Reference model: the rule as written in the IDC handout ------------
// "The middle bot will determine ... which unblocked exit has the fewest
//  dinos, with one caveat: if path 5 is unblocked, and no other unblocked
//  path has less than 3 dinos, the bots must choose to exit through path 5."
static int referenceExitPath(const int counts[4], const bool blocked[5]) {
  int fewest = -1;
  for (int p = 1; p <= 4; p++) {
    if (blocked[p - 1] || counts[p - 1] < 0) continue;            // closed or unknown
    if (fewest == -1 || counts[p - 1] < counts[fewest - 1]) fewest = p;
  }
  bool safeExists = fewest != -1 && counts[fewest - 1] < 3;
  if (!safeExists && !blocked[4]) return 5;                        // the caveat
  if (fewest == -1) return 5;                                      // nothing open at all
  return fewest;
}

static void testQtiState() {
  CHECK_EQ(qtiState(false, false, false), 0, "DDD = hash");
  CHECK_EQ(qtiState(true, false, true), 5, "LDL = centered");
  CHECK_EQ(qtiState(true, true, true), 7, "LLL = lost");
  CHECK_EQ(qtiState(false, true, true), 3, "DLL");
}

static void testLineCommand() {
  int l = 0, r = 0;
  CHECK_EQ(lineCommand(0, &l, &r), false, "hash state is left to the caller");
  CHECK_EQ(lineCommand(5, &l, &r), true, "centered has a command");
  CHECK_EQ(l, 1700, "centered -> left forward");
  CHECK_EQ(r, 1300, "centered -> right forward");
  lineCommand(1, &l, &r);  // line under the right sensor... drift left
  CHECK_EQ(l, 1500, "DDL left wheel");
  CHECK_EQ(r, 1300, "DDL right wheel");
  lineCommand(7, &l, &r);
  CHECK_EQ(l == 1500 && r == 1500, true, "lost line -> stop");
  for (int s = 1; s <= 7; s++) CHECK_EQ(lineCommand(s, &l, &r), true, "every non-hash state handled");
}

static void testProtocol() {
  int g = 0, d = 0;
  CHECK_EQ(decodeCount(53, &g, &d), true, "53 is group 1");
  CHECK_EQ(g, 1, "53 -> group 1");
  CHECK_EQ(d, 3, "53 -> 3 dinos");
  CHECK_EQ(decodeCount(84, &g, &d), true, "84 is group 4");
  CHECK_EQ(g * 10 + d, 44, "84 -> group 4, 4 dinos");
  CHECK_EQ(decodeCount(93, &g, &d), false, "our own path byte is ignored");
  CHECK_EQ(decodeCount(10, &g, &d), false, "noise below range is ignored");
  // Known quirk (documented in README "Future work"): the decoder doesn't
  // range-check the payload, so celebration letters 'B'/'C'/'D' (66-68)
  // would read as "group 2, 6-8 dinos". Harmless today - we only listen
  // before anyone broadcasts a letter - but pinned here so a change is visible.
  CHECK_EQ(decodeCount('B', &g, &d), true, "'B' (66) decodes as a group-2 message");
  CHECK_EQ(g * 10 + d, 26, "'B' -> group 2, 6 dinos");
  for (int p = 1; p <= 5; p++) CHECK_EQ(encodePath(p), 90 + p, "path byte = 90 + path");
  // round trip for every legal outer-group message
  for (int grp = 1; grp <= 4; grp++)
    for (int n = 0; n <= 4; n++) {
      decodeCount((grp + 4) * 10 + n, &g, &d);
      CHECK_EQ(g * 10 + d, grp * 10 + n, "encode/decode round trip");
    }
}

static void testExitPathExamples() {
  {  // safest open path wins
    int c[4] = {3, 0, 2, 1}; bool b[5] = {false, true, false, false, false};
    CHECK_EQ(chooseExitPath(c, b), 4, "path 2 blocked -> path 4 (1 dino)");
  }
  {  // no safe path, tunnels open
    int c[4] = {3, 4, 1, 3}; bool b[5] = {false, false, true, false, false};
    CHECK_EQ(chooseExitPath(c, b), 5, "only safe path blocked -> tunnels");
  }
  {  // no safe path, tunnels blocked -> least bad
    int c[4] = {3, 4, 4, 3}; bool b[5] = {true, false, false, false, true};
    CHECK_EQ(chooseExitPath(c, b), 4, "tunnels blocked -> least-bad path 4");
  }
  {  // ties go to the lowest path number
    int c[4] = {1, 1, 0, 0}; bool b[5] = {};
    CHECK_EQ(chooseExitPath(c, b), 3, "tie on 0 dinos -> path 3");
  }
  {  // a bot that never reported is never chosen
    int c[4] = {-1, 2, -1, -1}; bool b[5] = {};
    CHECK_EQ(chooseExitPath(c, b), 2, "unknown counts are skipped");
  }
  {  // everything blocked
    int c[4] = {0, 0, 0, 0}; bool b[5] = {true, true, true, true, true};
    CHECK_EQ(chooseExitPath(c, b), 5, "all blocked -> fallback to tunnels");
  }
}

static void testExitPathExhaustive() {
  int mismatches = 0;
  int c[4];
  bool b[5];
  for (int code = 0; code < 6 * 6 * 6 * 6; code++) {
    int x = code;
    for (int i = 0; i < 4; i++) { c[i] = x % 6 - 1; x /= 6; }
    for (int mask = 0; mask < 32; mask++) {
      for (int i = 0; i < 5; i++) b[i] = mask & (1 << i);
      ++checks;
      if (chooseExitPath(c, b) != referenceExitPath(c, b)) {
        if (++mismatches <= 5)
          printf("  FAIL exhaustive: counts=[%d %d %d %d] blocked=%02x got %d expected %d\n",
                 c[0], c[1], c[2], c[3], mask, chooseExitPath(c, b), referenceExitPath(c, b));
      }
    }
  }
  failures += mismatches;
  printf("  exhaustive exit-path check: %d combinations, %d mismatches\n", 6 * 6 * 6 * 6 * 32, mismatches);
}

static void testCelebration() {
  int c[4] = {0, 2, 3, 4};
  CHECK_EQ(chooseCelebration(5, c), 'D', "tunnels -> song");
  CHECK_EQ(chooseCelebration(1, c), 'B', "0 dinos -> light show");
  CHECK_EQ(chooseCelebration(2, c), 'B', "2 dinos -> light show");
  CHECK_EQ(chooseCelebration(3, c), 'C', "3 dinos -> dance");
  CHECK_EQ(chooseCelebration(4, c), 'C', "4 dinos -> dance");
}

int main() {
  printf("logic.cpp unit tests\n");
  testQtiState();
  testLineCommand();
  testProtocol();
  testExitPathExamples();
  testExitPathExhaustive();
  testCelebration();
  printf("%s: %d checks, %d failures\n", failures ? "FAILED" : "PASSED", checks, failures);
  return failures ? 1 : 0;
}
