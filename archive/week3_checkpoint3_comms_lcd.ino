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

// PING))) sensor signal pin
const int pingPin = 50;

// rcTime above this = dark, below = light
#define darkLightThreshold 300

// object closer than 2 inches = object present
#define objectDistanceIn 2

// XBee serial port
#define XBEE Serial2

// Parallax serial LCD on SoftwareSerial (transmit only), TX = pin 14
#define TxPin 14
SoftwareSerial mySerial = SoftwareSerial(255, TxPin);

Servo servoLeft;
Servo servoRight;

int hashCount = 0;      // number of hash marks crossed so far
bool objectAt[5];       // objectAt[i] = true if WE detected an object at hash i+1
                        // (object present at a hash = that path is blocked)
bool done = false;      // true after hash 5 so we only run the end sequence once

// team data array shown on the LCD: [S1 S2 S3 S4 S5]
// S[0..3] = dino counts for groups/paths 1-4 (from the outer bots)
// S[4]    = the path WE choose
int S[5] = { -1, -1, -1, -1, -1 };   // -1 = not received yet
int numReceived = 0;                  // how many outer counts we've decoded

void setup() {
  Serial.begin(9600);
  XBEE.begin(9600);

  // start the Parallax serial LCD
  mySerial.begin(9600);
  delay(100);
  mySerial.write(12);   // clear screen
  delay(10);
  mySerial.write(22);   // no cursor, no blink
  delay(10);
  mySerial.write(17);   // backlight on
  delay(10);

  servoLeft.attach(12);
  servoRight.attach(11);

  pinMode(redPin, OUTPUT);
  pinMode(greenPin, OUTPUT);
  pinMode(bluePin, OUTPUT);

  pinMode(extRedPin, OUTPUT);
  pinMode(extGreenPin, OUTPUT);
  pinMode(extBluePin, OUTPUT);
  setLED(255, 255, 255);
  setExtLED(false, false, false);
}

// sets both wheel speeds (1500 = stop)
// servos are mirrored: forward = left 1700, right 1300
void setServo(int leftMs, int rightMs) {
  servoLeft.writeMicroseconds(leftMs);
  servoRight.writeMicroseconds(rightMs);
}

// onboard LED (lower value = brighter)
void setLED(int redVal, int greenVal, int blueVal) {
  analogWrite(redPin, redVal);
  analogWrite(greenPin, greenVal);
  analogWrite(bluePin, blueVal);
}

// external LED (true = that color on)
void setExtLED(bool r, bool g, bool b) {
  if (EXT_COMMON_ANODE) { r = !r; g = !g; b = !b; }
  digitalWrite(extRedPin, r);
  digitalWrite(extGreenPin, g);
  digitalWrite(extBluePin, b);
}

// converts echo time to inches (same as lab 3)
float microsecondsToInches(long microseconds) {
  return microseconds / 74.074 / 2;
}

// sends one ping and returns the distance in inches
float readPingInches() {
  pinMode(pingPin, OUTPUT);
  digitalWrite(pingPin, LOW);
  delayMicroseconds(2);
  digitalWrite(pingPin, HIGH);
  delayMicroseconds(5);
  digitalWrite(pingPin, LOW);

  pinMode(pingPin, INPUT);
  long duration = pulseIn(pingPin, HIGH, 30000);  // 30 ms timeout

  if (duration == 0) return 999;   // no echo = nothing nearby
  return microsecondsToInches(duration);
}

// senses at the current hash, records blocked/free, flashes external LED
// object present -> green ; object absent -> red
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

void receiveData() {
  unsigned long start = millis();

  while (numReceived < 4 && millis() - start < 5000) {   // up to 5 s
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

// decodes one two-digit number that we are sent by the groups and stores it at the right index so we know group number nad no of dinos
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

// DECIDE: choose our path (S[4])
// A path qualifies only if: WE detected it free, we have its dino count,
// AND it has fewer than 3 dinos (3 or 4 = we wouldn't survive).
// Among the qualifying paths, pick the fewest dinos.
// If none qualify, choose path 5 (the tunnels).
void computeExitPath() {
  int bestPath = -1;
  int bestCount = 999;

  for (int i = 0; i < 4; i++) {
    bool weSawFree = !objectAt[i];              // we detected no object = open
    // candidate only if: open, we have its count, AND fewer than 3 dinos
    if (weSawFree && S[i] >= 0 && S[i] < 3) {
      if (S[i] < bestCount) {
        bestCount = S[i];
        bestPath = i + 1;
      }
    }
  }

  if (bestPath == -1) bestPath = 5;  // nothing qualifies -> tunnels

  S[4] = bestPath;
  Serial.print("chosen path: ");
  Serial.println(bestPath);
}

// SEND: transmit our chosen path over the XBee 
// We are group 5, so the value is (group + 4)*10 + path = 90 + path ; e.g. chosen path 3 -> value 93 ; path 5 -> value 95.
// Like the other groups (per the TA), we send ONE character whose ASCII
// code is that value, using print on a char. Printing a char sends one
// byte; printing an int would send text digits, which would break decoding.
// Flashes BLUE while sending and WHITE while receiving ASCII from others
void sendData() {
  int chosenPath = S[4];
  int value = 90 + chosenPath;     // group 5 prefix (9) + path

  Serial.print("sending chosen path as ASCII value: ");
  Serial.println(value);

  setExtLED(false, false, true);   // blue = transmitting
  XBEE.print(char(value));         // send the single char (one byte)
  delay(500);
  setExtLED(false, false, false);
}

// DISPLAY: show [S1 S2 S3 S4 S5] on the serial LCD i.e. like how many dinos (score) for each group/path
void displayArray() {
  mySerial.write(12);        // clear screen
  delay(10);                 // the clear command needs a moment

  mySerial.print("[");
  for (int i = 0; i < 5; i++) {
    if (S[i] < 0) mySerial.print("-");   // not received yet
    else          mySerial.print(S[i]);
    if (i < 4) mySerial.print(" ");
  }
  mySerial.print("]");
}

// runs at each hash: onboard color, sense, move on;
// at hash 5 also send/receive/decide/display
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
      computeExitPath();        // pick our path -> S[4]
      sendData();               // transmit our chosen path (90 + path)
      displayArray();           // show [S1 S2 S3 S4 S5]

      done = true;
      break;
  }
}

void loop() {
  if (done) return;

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
