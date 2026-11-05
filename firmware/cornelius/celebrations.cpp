// celebrations.cpp - see celebrations.h
#include "celebrations.h"
#include "config.h"
#include "drive.h"
#include "leds.h"
#include "display.h"

// ---------------- Light show ----------------
void lightShow() {
  for (int i = 0; i < 7; i++) {
    setOnboardLED(0, 255, 255); setExtLED(true,  false, false); delay(250);  // red
    setOnboardLED(255, 0, 255); setExtLED(false, true,  false); delay(250);  // green
    setOnboardLED(255, 255, 0); setExtLED(false, false, true);  delay(250);  // blue
    setOnboardLED(0, 0, 0);     setExtLED(true,  true,  true);  delay(250);  // white
  }
  onboardOff();
  extOff();
}

// ---------------- Dance ----------------
// Straight back-and-forth (no spins) so all five bots stay on the board
// and can move in sync without colliding.
void dance() {
  driveEnsureAttached();
  for (int i = 0; i < 2; i++) {
    driveReverseFor(1000); delay(300);
    driveForwardFor(1000); delay(300);
  }
  driveStop();
}

// ---------------- Song ----------------
// Each note is three Parallax LCD command bytes: duration, octave, note.
//   duration 208-214 = 1/64 ... whole note; octave 215-219 = octaves 3-7;
//   note 220-231 = A, A#, B, C ... G# within the octave; 232 = rest.
#define NUM_NOTES 14
static const uint8_t SONG_DUR[NUM_NOTES]  = {212, 213, 211, 212, 213, 212, 214, 214, 212, 212, 212, 213, 212, 214};
static const uint8_t SONG_OCT[NUM_NOTES]  = {215, 216, 216, 216, 216, 216, 216, 216, 216, 216, 216, 215, 216, 215};
static const uint8_t SONG_NOTE[NUM_NOTES] = {227, 220, 223, 222, 220, 227, 225, 222, 220, 223, 222, 230, 221, 227};

void playSong() {
  for (int k = 0; k < NUM_NOTES; k++) {
    lcdCommand(SONG_DUR[k]);
    lcdCommand(SONG_OCT[k]);
    lcdCommand(SONG_NOTE[k]);
    // wait out the note: a whole note (214) is 2 s, each step down halves it
    int len = 214 - SONG_DUR[k];
    float del = 2000 / pow(2, len);
    delay(int(del * 1.1));
  }
}

void perform(char celebration) {
  if      (celebration == 'B') lightShow();
  else if (celebration == 'C') dance();
  else if (celebration == 'D') playSong();
}
