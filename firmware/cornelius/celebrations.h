// celebrations.h - the three possible endings of a run.
#pragma once
#include <Arduino.h>

void lightShow();   // 'B' safe path:   ~7 s RGB color cycle on both LEDs
void dance();       // 'C' eaten:       synchronized back-and-forth drive
void playSong();    // 'D' the tunnels: Hedwig's Theme on the LCD piezo

// Runs the celebration for a letter ('B', 'C' or 'D').
void perform(char celebration);
