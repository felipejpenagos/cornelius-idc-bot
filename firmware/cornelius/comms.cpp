// comms.cpp - see comms.h
#include "comms.h"
#include "config.h"
#include "leds.h"
#include "logic.h"

void commsBegin() { XBEE.begin(XBEE_BAUD); }

// Stores one decoded count and gives visual + serial feedback.
static void storeCount(int value, int counts[4], int* numReceived) {
  int group, dinos;
  if (!decodeCount(value, &group, &dinos)) return;   // not for us (or our own echo)

  if (counts[group - 1] < 0) (*numReceived)++;       // count each group once
  counts[group - 1] = dinos;

  setOnboardLED(0, 0, 0);                            // white flash = message received
  delay(100);
  onboardOff();

  Serial.print("decoded group ");
  Serial.print(group);
  Serial.print(" = ");
  Serial.print(dinos);
  Serial.println(" dinos");
}

int receiveCounts(int counts[4], int alreadyReceived) {
  int numReceived = alreadyReceived;
  unsigned long start = millis();

  // Bounded window: a missing or late bot can't stall us forever.
  while (numReceived < NUM_OUTER_GROUPS && millis() - start < RX_WINDOW_MS) {
    if (XBEE.available()) {
      int value = XBEE.read();         // one byte = one whole message
      if (value < 0) continue;
      storeCount(value, counts, &numReceived);
    }
  }

  Serial.print("counts now: ");
  for (int i = 0; i < NUM_OUTER_GROUPS; i++) { Serial.print(counts[i]); Serial.print(' '); }
  Serial.println();
  return numReceived;
}

void sendChosenPath(int path) {
  int value = encodePath(path);

  Serial.print("sending chosen path as ASCII value: ");
  Serial.println(value);

  setExtLED(false, false, true);   // blue = transmitting
  XBEE.print(char(value));         // print a char -> exactly one byte on the air
  delay(500);
  extOff();
}

void broadcastCelebration(char celebration) {
  XBEE.print(celebration);
  delay(100);                      // let the byte leave before we start moving
}
