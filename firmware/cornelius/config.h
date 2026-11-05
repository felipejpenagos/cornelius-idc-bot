// config.h - every pin, threshold and timing constant in one place.
//
// Target: Arduino Mega 2560 on a Parallax CX-Bot shield (ECE 110, Duke).
// Change wiring or tuning here; no other file hard-codes a pin number.
#pragma once

// ---------------- Drive (continuous-rotation servos) ----------------
// Servos are mounted mirrored, so "forward" = left 1700 us, right 1300 us.
#define PIN_SERVO_LEFT   12
#define PIN_SERVO_RIGHT  11
#define SERVO_STOP       1500
#define SERVO_FWD_L      1700
#define SERVO_FWD_R      1300
#define SERVO_REV_L      1300
#define SERVO_REV_R      1700

// ---------------- QTI line sensors (left, center, right) ----------------
#define PIN_QTI_LEFT     47
#define PIN_QTI_CENTER   51
#define PIN_QTI_RIGHT    52
// RC decay time (us) above this = dark surface, below = light surface.
#define QTI_DARK_THRESHOLD_US 300

// ---------------- PING))) ultrasonic sensor ----------------
// One signal pin is used for both the trigger pulse and the echo.
#define PIN_PING             50
#define PING_TIMEOUT_US      30000UL  // ~5 m round trip; no echo -> "nothing there"
#define PING_NO_ECHO_IN      999
#define OBJECT_DISTANCE_IN   2        // object within 2 in -> hash is occupied
#define US_PER_INCH          74.074   // speed of sound: ~74 us per inch

// ---------------- Onboard RGB LED (common anode: 0 = on, 255 = off) -------
#define PIN_LED_R  45
#define PIN_LED_G  44
#define PIN_LED_B  46

// ---------------- External RGB LED (breadboard) ----------------
// Each name must point at the leg of that color.
#define PIN_EXT_R  6
#define PIN_EXT_G  5
#define PIN_EXT_B  7
#define EXT_COMMON_ANODE false  // true if the LED's long pin goes to 5V

// ---------------- Radio + display ----------------
#define XBEE             Serial2  // XBee on hardware UART 2
#define XBEE_BAUD        9600
#define PIN_LCD_TX       14       // Parallax serial LCD, transmit-only SoftwareSerial
#define LCD_BAUD         9600
#define RX_WINDOW_MS     15000UL  // how long we wait for the other four bots

// ---------------- Course / protocol ----------------
#define NUM_HASHES       5
#define NUM_OUTER_GROUPS 4
#define OUR_GROUP        5        // middle bot
#define SAFE_DINO_LIMIT  3        // 3+ dinos on a path = not survivable
#define TUNNEL_PATH      5        // path 5 = the Duke Tunnels (last resort)
