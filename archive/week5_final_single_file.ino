// ECE 110 IDC - Group 5 (middle group), full system code
// Sensor: PING))) ultrasonic   Component: external + onboard RGB LEDs
// What this program does, start to finish:
//   1. LINE FOLLOWING - follows the dark line with three QTI sensors
//   2. PRESENCE OF OBJECT - at each hash, the PING sensor checks for a dino
//   3. XBEE COMMUNICATION - receives the other groups' counts, sends our path
//   4. DISPLAY DATA - shows the team array on the LCD
//   5. DETERMINE CELEBRATION - picks light show / dance / song from the result
//   6. PERFORM CELEBRATION - runs it and tells everyone to start together
// libraries 
#include <Servo.h>
#include <SoftwareSerial.h>

// line sensor pins (left, center, right)
#define lineSensor1 47
#define lineSensor2 51
#define lineSensor3 52

// onboard RGB LED pins (common-anode: 0 = on, 255 = off)
#define redPin 45
#define greenPin 44
#define bluePin 46

// external RGB LED pins -- each name must point at the leg of that color
#define extRedPin 6
#define extGreenPin 5
#define extBluePin 7
#define EXT_COMMON_ANODE false   // true if the LED's long pin goes to 5V

// song data (control bytes the LCD's speaker understands) defining notes for play song function
// each note needs a duration byte, an octave byte, and a note byte
#define num 14
int durs[num] = {
  212, 213, 211, 212, 213,
  212, 214, 214, 212, 212,
  212, 213, 212, 214
};

int octs[num] = {
  215, 216, 216, 216, 216,
  216, 216, 216, 216, 216,
  216, 215, 216, 215
};

int notes[num] = {
  227, 220, 223, 222, 220,
  227, 225, 222, 220, 223,
  222, 230, 221, 227
};


// PING))) sensor signal pin - one signal pin does both trigger and echo 
const int pingPin = 50;

// a QTI rcTime above this = dark surface, below = light surface
#define darkLightThreshold 300

// object closer than 2 inches = object present (dino at hash)
#define objectDistanceIn 2

// the serial port the XBee radio is plugged into
#define XBEE Serial2

// Parallax serial LCD on SoftwareSerial (transmit only), TX = pin 14
#define TxPin 14
SoftwareSerial mySerial = SoftwareSerial(255, TxPin);

Servo servoLeft;
Servo servoRight;

int hashCount = 0;      // number of hash marks crossed so far
bool objectAt[5];       // objectAt[i] = true if WE detected an object at hash i+1
                        // for the middle group, hash i+1 = path i+1, so
                        // objectAt[i] = true means path i+1 is BLOCKED
                        // (objectAt[4] = whether path 5 / the tunnels is blocked)
bool done = false;      // true after hash 5 so we only run the end sequence once

// team data array shown on the LCD: [S1 S2 S3 S4 S5]
// S[0..3] = dino counts for paths 1-4 (from the outer bots)
// S[4]    = the path WE choose
int S[5] = { -1, -1, -1, -1, -1 };   // -1 = not received yet
int numReceived = 0;                  // how many outer counts we've decoded

// setup: configure all hardware ONCE so nothing resets mid run
void setup() {
  Serial.begin(9600); // serial monitor, for debugging
  XBEE.begin(9600); // xbee radio

  // start the Parallax serial LCD and put it in a clean state
  mySerial.begin(9600);
  delay(100);
  mySerial.write(12);   // clear screen
  delay(10);
  mySerial.write(22);   // no cursor, no blink
  delay(10);
  mySerial.write(17);   // backlight on
  delay(10);

  servoLeft.attach(12); // left wheel
  servoRight.attach(11); // right wheel

  pinMode(redPin, OUTPUT); // onboard LED
  pinMode(greenPin, OUTPUT);
  pinMode(bluePin, OUTPUT);

  pinMode(extRedPin, OUTPUT); // external LED
  pinMode(extGreenPin, OUTPUT);
  pinMode(extBluePin, OUTPUT);
  setLED(255, 255, 255); // both LEDs start offf
  setExtLED(false, false, false);
}

// helpder functions reused everywhere
// sets both wheel speeds (1500 = stop)
// servos are mirrored: forward = left 1700, right 1300
void setServo(int leftMs, int rightMs) {
  servoLeft.writeMicroseconds(leftMs);
  servoRight.writeMicroseconds(rightMs);
}

// sets onboard LED color (lower value = brighter, since common-anode)
void setLED(int redVal, int greenVal, int blueVal) {
  analogWrite(redPin, redVal);
  analogWrite(greenPin, greenVal);
  analogWrite(bluePin, blueVal);
}

// sets the external LED (true = that color on)
// flips the logic automatically if LED is common anode
void setExtLED(bool r, bool g, bool b) {
  if (EXT_COMMON_ANODE) { r = !r; g = !g; b = !b; }
  digitalWrite(extRedPin, r);
  digitalWrite(extGreenPin, g);
  digitalWrite(extBluePin, b);
}

//  - INPUT signal to the sensor: a short HIGH pulse on the signal pin,
//    which tells the PING to send out a 40 kHz ultrasonic burst.
//  - OUTPUT signal from the sensor: the same pin then goes HIGH for a
//    length of time equal to the sound's round-trip travel time (the echo).
//  - We do NOT use a sensor library; the PING outputs a plain digital
//    pulse, so we read it with the built-in pulseIn(), then convert the
//    time to a distance ourselves with the formula below.

// converts echo time to inches (same as lab 3), ~74 us per inch, divided by 2 because the sound goes out AND back.
float microsecondsToInches(long microseconds) {
  return microseconds / 74.074 / 2;
}

// sends one ping and returns the distance in inches to the nearest object
// this is where code turns sensor voltage into a number
float readPingInches() {
  // sends trigger pulse, our input to the sensor
  pinMode(pingPin, OUTPUT);
  digitalWrite(pingPin, LOW);
  delayMicroseconds(2);
  digitalWrite(pingPin, HIGH); // short high pulse, ping now 
  delayMicroseconds(5);
  digitalWrite(pingPin, LOW);

// listen for the echo (the sensor's OUTPUT). pulseIn measures how long
// the pin stays HIGH, which is the round-trip time of the sound.
  pinMode(pingPin, INPUT);
  long duration = pulseIn(pingPin, HIGH, 30000);  // 30 ms timeout

  if (duration == 0) return 999;   // no echo = nothing nearby
  return microsecondsToInches(duration);
}

// senses for an object at the current hash, records blocked/free, flashes external LED
// object present -> flash green ; object absent -> flash red
void senseAtHash() {
  float inches = readPingInches();
  bool present = (inches <= objectDistanceIn);

  objectAt[hashCount - 1] = present;   // true = path blocked

  Serial.print(present ? "true" : "false");
  Serial.print(" at hash ");
  Serial.print(hashCount);
  Serial.print(" (");
  Serial.print(inches);
  Serial.println(" in)");

  if (present) setExtLED(false, true, false);   // green = object present
  else         setExtLED(true, false, false);   // red = object absent
  delay(250);
  setExtLED(false, false, false);
}

// listens for the 4 outer groups' dino counts (up to 10 s)
void receiveData() {
  unsigned long start = millis();

  while (numReceived < 4 && millis() - start < 15000) {
    if (XBEE.available()) {
      int value = XBEE.read();   // read one byte; this IS the ASCII number
      if (value < 0) continue;   // nothing actually read
      decodeNumber(value);       // the ASCII value is the number to decode
    }
  }

  Serial.print("counts now: ");
  for (int i = 0; i < 4; i++) { Serial.print(S[i]); Serial.print(' '); }
  Serial.println();
}

// decodes one two-digit number that we are sent by the groups and stores it
// at the right index so we know group number and number of dinos
void decodeNumber(int number) {
  int dinos = number % 10;           // ones digit = dino count
  int group = number / 10 - 4;       // tens digit - 4 = group number

  if (group >= 1 && group <= 4) {    // only accept valid group numbers
    if (S[group - 1] < 0) numReceived++;   // count it once
    S[group - 1] = dinos;            // index group-1 gets this count

    // white flash = received a message
    setLED(0, 0, 0);
    delay(100);
    setLED(255, 255, 255);

    Serial.print("decoded group ");
    Serial.print(group);
    Serial.print(" = ");
    Serial.print(dinos);
    Serial.println(" dinos");
  }
}

// DECIDE: choose our path and store it in S[4]
// Covers all three outcomes from the whiteboard:
//   1. a free path 1-4 with FEWER than 3 dinos  -> pick the fewest -> LIGHT SHOW
//   2. else if path 5 (the tunnels) is free     -> path 5          -> SONG
//   3. else (even path 5 is blocked)            -> least-dino free
//      path 1-4, even if it has 3+ dinos        -> DANCE (eaten)
void computeExitPath() {
  int bestPath = -1;
  int bestCount = 999;

  // step 1: look for a free 1-4 path with fewer than 3 dinos
  for (int i = 0; i < 4; i++) {
    bool weSawFree = !objectAt[i];              // no object = path open
    if (weSawFree && S[i] >= 0 && S[i] < 3) {
      if (S[i] < bestCount) {
        bestCount = S[i];
        bestPath = i + 1;
      }
    }
  }

  if (bestPath == -1) {
    // step 2: no safe 1-4 path. if the tunnels (path 5) are open, take them
    if (!objectAt[4]) {
      bestPath = 5;
    } else {
      // step 3: tunnels blocked too, so we're forced onto a bad 1-4 path.
      // pick the free one with the fewest dinos (it will have 3 or more)
      for (int i = 0; i < 4; i++) {
        bool weSawFree = !objectAt[i];
        if (weSawFree && S[i] >= 0) {
          if (S[i] < bestCount) {
            bestCount = S[i];
            bestPath = i + 1;
          }
        }
      }
      if (bestPath == -1) bestPath = 5;   // nothing free at all, fall back
    }
  }

  S[4] = bestPath;
  Serial.print("chosen path: ");
  Serial.println(bestPath);
}

// SEND PATH: tell every group which path we finalized, over the XBee.
// We are group 5, so the value is 90 + path ; e.g. path 3 -> 93, path 5 -> 95.
// We send ONE character (a char = one byte); an int would send text digits.
// Flashes BLUE while sending.
void sendData() {
  int chosenPath = S[4];
  int value = 90 + chosenPath;

  Serial.print("sending chosen path as ASCII value: ");
  Serial.println(value);

  setExtLED(false, false, true);   // blue = transmitting
  XBEE.print(char(value));         // send one byte
  delay(500);
  setExtLED(false, false, false);
}

// DECIDE THE CELEBRATION from our chosen path and its dino count.
// Because WE pick the path, we already know everything needed to decide:
//   path 5                    -> 'D' song
//   path 1-4, fewer than 3    -> 'B' light show
//   path 1-4, 3 or more       -> 'C' dance
char decideCelebration() {
  int path = S[4];
  if (path == 5) return 'D';                 // tunnels -> song
  int dinos = S[path - 1];                   // dinos on the chosen 1-4 path
  if (dinos >= 0 && dinos < 3) return 'B';   // safe path -> light show
  return 'C';                                // 3+ dinos -> dance (eaten)
}

// BROADCAST + RUN the celebration. We decide it, send the one character to
// every group, and perform it ourselves right away so the whole section
// starts together (the broadcast is the shared start signal).
void runCelebration() {
  char c = decideCelebration();
  Serial.print("celebration decided: ");
  Serial.println(c);

  XBEE.print(c);        // tell everyone which celebration to do
  delay(100);           // let the byte go out before we start moving

  if (c == 'B') lightShow();
  else if (c == 'C') dance();
  else if (c == 'D') play_song();

  displayArray();   // put the array back up right after celebrating

  // the run is over, so detach the servos no matter which celebration ran.
  // this stops them from twitching/holding once we're done.
  servoLeft.detach();
  servoRight.detach();
}

// DISPLAY: show [S1 S2 S3 S4 S5] on the serial LCD and the serial monitor
// S1-S4 = dinos per path, S5 = the final path we chose
void displayArray() {
  // print to the LCD
  mySerial.write(12);        // clear screen
  delay(10);                 // the clear command needs a moment
  mySerial.print("[");
  for (int i = 0; i < 5; i++) {
    if (S[i] < 0) mySerial.print("-");   // not received yet
    else          mySerial.print(S[i]);
    if (i < 4) mySerial.print(" ");
  }
  mySerial.print("]");

  // also print to the serial monitor for debugging
  Serial.print("array [S1 S2 S3 S4 S5] = [");
  for (int i = 0; i < 5; i++) {
    if (S[i] < 0) Serial.print("-");
    else          Serial.print(S[i]);
    if (i < 4) Serial.print(" ");
  }
  Serial.println("]");
  Serial.print("final chosen path (S5) = ");
  Serial.println(S[4]);
}

// REFRESH: re-print the array in place without clearing the screen.
// Used to keep the array always showing after we're done, with no flicker.
void refreshArray() {
  mySerial.write(128);       // move cursor to line 1, column 0 (no clear)
  mySerial.print("[");
  for (int i = 0; i < 5; i++) {
    if (S[i] < 0) mySerial.print("-");
    else          mySerial.print(S[i]);
    if (i < 4) mySerial.print(" ");
  }
  mySerial.print("]");
}

// runs at each hash: onboard color, sense, move on;
// at hash 5 also receive/decide/send/display/celebrate
void handleHash() {
  hashCount++;
  Serial.print("hash ");
  Serial.println(hashCount);

  switch (hashCount) {
    case 1:
      setLED(0, 255, 0);        // purple
      delay(1000); setLED(255, 255, 255);
      senseAtHash();
      setServo(1700, 1300); delay(250); setServo(1500, 1500);
      break;
    case 2:
      setLED(255, 0, 255);      // green
      delay(1000); setLED(255, 255, 255);
      senseAtHash();
      setServo(1700, 1300); delay(250); setServo(1500, 1500);
      break;
    case 3:
      setLED(255, 255, 0);      // blue
      delay(1000); setLED(255, 255, 255);
      senseAtHash();
      setServo(1700, 1300); delay(250); setServo(1500, 1500);
      break;
    case 4:
      setLED(0, 255, 255);      // red
      delay(1000); setLED(255, 255, 255);
      senseAtHash();
      setServo(1700, 1300); delay(250); setServo(1500, 1500);
      break;
    case 5:
      setLED(0, 0, 0);          // white
      delay(1000); setLED(255, 255, 255);
      senseAtHash();
      setServo(1500, 1500);     // last hash: stop for good

      receiveData();            // decode the 4 outer counts
      displayArray();           // show the received counts first [S1 S2 S3 S4 -]
                                // (S5 is still blank until we decide below)

      // only now, after the array is up and the data is in, do we finalize
      computeExitPath();        // pick our path -> S[4]
      sendData();               // tell everyone the chosen path (90 + path)
      displayArray();           // update the display to show S5 too
      runCelebration();         // decide, broadcast, and run the celebration

      done = true;
      break;
  }
}

void loop() {
  if (done) {
    // keep the array showing on the LCD at all times. re-print it in place
    // once a second so it stays up even after the celebration.
    static unsigned long lastRefresh = 0;
    if (millis() - lastRefresh > 1000) {
      refreshArray();
      lastRefresh = millis();
    }
    return;
  }

  int qti1 = rcTime(lineSensor1);
  int qti2 = rcTime(lineSensor2);
  int qti3 = rcTime(lineSensor3);

  int qtiBinary1 = (qti1 > darkLightThreshold) ? 0 : 1;
  int qtiBinary2 = (qti2 > darkLightThreshold) ? 0 : 1;
  int qtiBinary3 = (qti3 > darkLightThreshold) ? 0 : 1;

  int state = 4 * qtiBinary1 + 2 * qtiBinary2 + qtiBinary3;

  switch (state) {
    case 0:  setServo(1500, 1500); handleHash(); return;   // DDD hash
    case 1:  setServo(1500, 1300); break;   // DDL drift left
    case 2:  setServo(1500, 1500); break;   // DLD unexpected
    case 3:  setServo(1300, 1300); break;   // DLL turn left
    case 4:  setServo(1700, 1500); break;   // LDD drift right
    case 5:  setServo(1700, 1300); break;   // LDL forward
    case 6:  setServo(1700, 1700); break;   // LLD turn right
    case 7:  setServo(1500, 1500); break;   // LLL line lost
    default: break;
  }
}

// measures QTI capacitor decay time (darker = longer)
long rcTime(int pin) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, HIGH);
  delay(1);
  pinMode(pin, INPUT);
  digitalWrite(pin, LOW);
  long time = micros();
  while (digitalRead(pin));
  time = micros() - time;
  return time;
}

// Celebrations
// DANCE: one 360 spin, forward, back, then one more 360 spin.
// Spins are in place so the bot doesn't drift off the mat.
// Tune the spin and drive delays so the moves look right on your bot.
void dance() {
 // reattach servos if detached
if (!servoLeft.attached()) {
servoLeft.attach(12);
}
if (!servoRight.attached()) {
servoRight.attach(11);
}

// move backward
setServo(1300, 1700);
delay(1000);
setServo(1500, 1500);
delay(300);

// move forward
setServo(1700, 1300);
delay(1000);
setServo(1500, 1500);
delay(300);

// move backward
setServo(1300, 1700);
delay(1000);
setServo(1500, 1500);
delay(300);

// move forward
setServo(1700, 1300);
delay(1000);
setServo(1500, 1500);
delay(300);

// stop
setServo(1500, 1500);
// (servos are detached in runCelebration after any celebration finishes)
}

// LIGHT SHOW: celebratory color cycle, no movement. About 7 seconds.
void lightShow() {
  for (int i = 0; i < 7; i++) {
    setLED(0, 255, 255);   setExtLED(true, false, false);  delay(250);  // red
    setLED(255, 0, 255);   setExtLED(false, true, false);  delay(250);  // green
    setLED(255, 255, 0);   setExtLED(false, false, true);  delay(250);  // blue
    setLED(0, 0, 0);       setExtLED(true, true, true);    delay(250);  // white
  }
  setLED(255, 255, 255);         // onboard off
  setExtLED(false, false, false);// external off
}

// SONG: plays our mysterious song (Harry Potter / Hedwig's Theme) on the LCD
void play_song() {
  for (long k = 0; k < num; k++) {
    mySerial.write(durs[k]); mySerial.write(octs[k]); mySerial.write(notes[k]);
    int len = 214 - durs[k];
    float del = 2000 / pow(2, len);
    delay(int(del * 1.1));
  }
}
