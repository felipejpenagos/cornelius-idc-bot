// display.cpp - see display.h
#include "display.h"
#include <SoftwareSerial.h>
#include "config.h"

// Transmit-only: RX = 255 (unused).
static SoftwareSerial lcd(255, PIN_LCD_TX);

// Parallax serial LCD control bytes
static const uint8_t LCD_CLEAR        = 12;
static const uint8_t LCD_CURSOR_OFF   = 22;
static const uint8_t LCD_BACKLIGHT_ON = 17;
static const uint8_t LCD_HOME_LINE1   = 128;

void displayBegin() {
  lcd.begin(LCD_BAUD);
  delay(100);
  lcd.write(LCD_CLEAR);        delay(10);
  lcd.write(LCD_CURSOR_OFF);   delay(10);
  lcd.write(LCD_BACKLIGHT_ON); delay(10);
}

// Writes "[a b c d e]" to any Print target (LCD or serial monitor).
static void printArray(Print& out, const int team[5]) {
  out.print("[");
  for (int i = 0; i < 5; i++) {
    if (team[i] < 0) out.print("-");
    else             out.print(team[i]);
    if (i < 4) out.print(" ");
  }
  out.print("]");
}

void displayArray(const int team[5]) {
  lcd.write(LCD_CLEAR);
  delay(10);                   // the clear command needs a moment
  printArray(lcd, team);

  Serial.print("array [S1 S2 S3 S4 S5] = ");
  printArray(Serial, team);
  Serial.println();
  Serial.print("final chosen path (S5) = ");
  Serial.println(team[4]);
}

void refreshArray(const int team[5]) {
  lcd.write(LCD_HOME_LINE1);   // cursor to line 1, col 0, no clear
  printArray(lcd, team);
}

void lcdCommand(uint8_t b) { lcd.write(b); }
