// =============================================================================
//  Cornelius - ECE 110 Integrated Design Challenge, Team 5 (middle bot)
//  Duke University, Fall 2026
//
//  An autonomous line-following robot that is one of five bots cooperating
//  over XBee radio. The four outer bots each count "dinosaurs" on their
//  path; Cornelius drives the middle path, checks which escape routes are
//  physically blocked, gathers everyone's counts, picks the exit, tells the
//  whole section, and leads the synchronized celebration.
//
//  Run, start to finish:
//    1. FOLLOW the line with three QTI sensors
//    2. SENSE at each of 5 hash marks with a PING))) ultrasonic sensor
//    3. RECEIVE the four outer bots' dino counts over XBee
//    4. DECIDE the exit path              (logic.cpp - pure, unit tested)
//    5. DISPLAY [S1 S2 S3 S4 S5] on the LCD and BROADCAST the path
//    6. CELEBRATE: light show / dance / song, started together by our broadcast
//
//  Module map:
//    config.h          pins, thresholds, timing
//    logic.*           decisions & protocol (no hardware - host testable)
//    drive.*           servos + QTI line sensing
//    sensing.*         PING))) distance -> object present?
//    comms.*           XBee send / receive
//    display.*         serial LCD
//    leds.*            onboard + external RGB status LEDs
//    celebrations.*    light show, dance, song
// =============================================================================
#include "config.h"
#include "logic.h"
#include "drive.h"
#include "sensing.h"
#include "comms.h"
#include "display.h"
#include "leds.h"
#include "celebrations.h"

// ---------------- Run state ----------------
int  hashCount = 0;                 // hash marks crossed so far
bool blocked[NUM_HASHES];           // blocked[i]: object seen at hash i+1 -> path i+1 closed
int  team[5] = {-1, -1, -1, -1, -1};  // [S1..S4 dino counts, S5 our chosen path]; -1 = unknown
int  numReceived = 0;               // outer bots heard from
bool done = false;                  // run finished; only keep the LCD alive

// Onboard LED color at each hash (common anode, 0 = on):
//   purple, green, blue, red, white
const int HASH_COLOR[NUM_HASHES][3] = {
  {  0, 255,   0},
  {255,   0, 255},
  {255, 255,   0},
  {  0, 255, 255},
  {  0,   0,   0},
};

void setup() {
  Serial.begin(9600);   // serial monitor, for debugging
  commsBegin();
  displayBegin();
  driveBegin();
  ledsBegin();
}

// After the last hash: gather data, decide, announce, celebrate.
void finishRun() {
  numReceived = receiveCounts(team, numReceived);
  displayArray(team);                       // [S1 S2 S3 S4 -] first

  team[4] = chooseExitPath(team, blocked);  // S5
  Serial.print("chosen path: ");
  Serial.println(team[4]);

  sendChosenPath(team[4]);
  displayArray(team);                       // now with S5

  char celebration = chooseCelebration(team[4], team);
  Serial.print("celebration decided: ");
  Serial.println(celebration);
  broadcastCelebration(celebration);        // the section's shared start signal
  perform(celebration);

  displayArray(team);                       // put the array back up
  driveDetach();                            // stop holding the wheels: saves battery
}

void handleHash() {
  hashCount++;
  Serial.print("hash ");
  Serial.println(hashCount);
  if (hashCount > NUM_HASHES) return;

  const int* c = HASH_COLOR[hashCount - 1];
  setOnboardLED(c[0], c[1], c[2]);
  delay(1000);
  onboardOff();

  blocked[hashCount - 1] = senseObjectAtHash(hashCount);

  if (hashCount < NUM_HASHES) {
    driveForwardFor(250);   // nudge past the hash so we don't re-detect it
  } else {
    driveStop();            // last hash: stop for good
    finishRun();
    done = true;
  }
}

void loop() {
  if (done) {
    // Keep the array on the LCD indefinitely (re-print once a second).
    static unsigned long lastRefresh = 0;
    if (millis() - lastRefresh > 1000) {
      refreshArray(team);
      lastRefresh = millis();
    }
    return;
  }

  int state = readLineState();
  if (state == 0) {           // DDD: all sensors on dark = hash mark
    driveStop();
    handleHash();
    return;
  }

  int left, right;
  if (lineCommand(state, &left, &right)) drive(left, right);
}
