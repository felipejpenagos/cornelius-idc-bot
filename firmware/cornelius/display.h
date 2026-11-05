// display.h - Parallax 2x16 serial LCD (also drives the piezo for the song).
//
// The course-required readout is the team array  [S1 S2 S3 S4 S5]:
//   S1-S4 = dino counts from the four outer bots ("-" = not received yet)
//   S5    = the exit path we chose
#pragma once
#include <Arduino.h>

void displayBegin();

// Clears the LCD and prints the array; also logs it to the serial monitor.
void displayArray(const int team[5]);

// Re-prints the array in place (no clear) - flicker-free keep-alive.
void refreshArray(const int team[5]);

// Sends one raw command byte to the LCD (used for the song's note codes).
void lcdCommand(uint8_t b);
