// comms.h - XBee radio link between the five bots (protocol in logic.h).
#pragma once
#include <Arduino.h>

void commsBegin();

// Listens for the four outer bots' dino counts for up to RX_WINDOW_MS.
// counts[i] is filled for each group heard from (left at -1 otherwise);
// returns early once all four have reported. Duplicate messages from a
// group overwrite its slot but are only counted once. Returns how many
// distinct groups have reported.
int receiveCounts(int counts[4], int alreadyReceived);

// Broadcasts our chosen path (one byte, 90 + path). External LED = blue.
void sendChosenPath(int path);

// Broadcasts the celebration letter; doubles as the section's start signal.
void broadcastCelebration(char celebration);
