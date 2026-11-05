<div align="center">

# Cornelius 🦖

**An autonomous, radio-coordinated robot that leads a five-bot team out of a dinosaur-infested campus.**

Duke ECE 110 · Integrated Design Challenge · Fall 2026 · Team 5 (middle bot)

![Arduino Mega 2560](https://img.shields.io/badge/Arduino-Mega%202560-00979D?logo=arduino&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-firmware-00599C?logo=cplusplus&logoColor=white)
![XBee](https://img.shields.io/badge/radio-XBee-4B8BBE)
![Tests](https://img.shields.io/badge/tests-41%2C535%20checks%20passing-2EA44F)

<img src="docs/images/hero.jpg" alt="Cornelius from the front, top and back" width="100%">

</div>

---

## Overview

Five robots, one game board, and no human in the loop. Each bot follows a taped line, stops at five hash marks, and senses what's there. The four **outer** bots count "dinosaurs" (objects) on their escape route. **Cornelius**, the middle bot, uses an ultrasonic sensor to work out which routes are physically blocked. Then it:

1. collects every team's count over a **shared XBee radio channel**,
2. **decides** the safest exit for the whole section,
3. **broadcasts** the decision, and
4. kicks off a **synchronized celebration** across all five bots: a light show, a dance or a song.

That makes Cornelius the hub of the system: the only bot that sees the full picture and the one that tells the others what to do.

### Highlights

- **Embedded firmware in modular C++.** Hardware drivers, the radio protocol and decision logic are separate modules. The decision "brain" has no hardware dependencies at all.
- **Exhaustively verified strategy.** The exit-path algorithm is checked against a literal model of the course rules on **every possible input** (41,472 combinations).
- **Host-side hardware simulator.** A mock Arduino runs the real firmware against scripted runs (sensor readings, radio traffic, a missing teammate) and records every servo pulse, LED change, radio byte and LCD write with timestamps.
- **A refactor proven to change nothing.** The simulator replays the original single-file competition sketch and the modular version, and the two hardware traces match **event for event**.
- **Robust multi-agent communication.** One-byte messages, de-duplication, ignoring its own echo, and a bounded 15 s listening window, so a missing or late teammate can't stall the section.

---

## The challenge: *Jurassic Duke*

Dinosaurs have escaped a research lab and taken over campus, and the team has to pick an escape route. Each outer bot scouts one route with a different sensor: RFID, a color sensor, an IR thermal sensor or a Hall-effect sensor. Three or more dinosaurs on a route means you don't make it. The Duke Tunnels (path 5) are the last-resort gamble.

| Bot | Sensor | Job |
|---|---|---|
| Groups 1–4 (outer) | RFID · color · IR thermal · Hall effect | Count dinosaurs (objects) on their own route |
| **Group 5: Cornelius** | **PING))) ultrasonic** | Check which routes are blocked, gather the counts, choose the exit, start the celebration |

At each hash mark every bot flashes its onboard LED (purple → green → blue → red → white), senses, and shows the result on an external LED: green for an object, red for none. At the end, every bot must show the team array `[S1 S2 S3 S4 S5]` on its LCD: four dino counts plus the chosen path.

---

## How it works

### System architecture

```mermaid
flowchart LR
  subgraph Sensors
    QTI["3× QTI<br/>line sensors"]
    PING["PING)))<br/>ultrasonic"]
    RX["XBee<br/>receive"]
  end

  subgraph Firmware["Firmware (Arduino Mega 2560)"]
    DRIVE["drive<br/>line following"]
    SENSE["sensing<br/>object at hash?"]
    COMMS["comms<br/>radio protocol"]
    LOGIC["logic<br/>exit path + celebration<br/><i>pure, unit-tested</i>"]
    MAIN["cornelius.ino<br/>run state machine"]
  end

  subgraph Outputs
    SERVO["2× servos"]
    LEDS["onboard +<br/>external RGB LEDs"]
    LCD["serial LCD<br/>+ piezo"]
    TX["XBee<br/>broadcast"]
  end

  QTI --> DRIVE --> SERVO
  PING --> SENSE
  RX --> COMMS
  SENSE --> MAIN
  COMMS --> MAIN
  MAIN <--> LOGIC
  MAIN --> LEDS
  MAIN --> LCD
  MAIN --> COMMS --> TX
```

### One full run

```mermaid
sequenceDiagram
  autonumber
  participant O as Outer bots (1–4)
  participant C as Cornelius (5)
  participant All as Whole section

  Note over C: Follow line, stop at hashes 1–5<br/>PING each hash: blocked or open?
  O->>C: dino counts (1 byte each, e.g. 72 = group 3, 2 dinos)
  Note over C: Listen ≤ 15 s · de-dup · ignore own echo
  C->>C: LCD shows [S1 S2 S3 S4 -]
  C->>C: chooseExitPath()
  C->>All: chosen path (90 + path, e.g. 94)
  C->>C: LCD shows [S1 S2 S3 S4 S5]
  C->>All: celebration letter 'B' / 'C' / 'D' (shared start signal)
  Note over O,C: Everyone celebrates in sync
  Note over C: Detach servos · keep LCD refreshed
```

### Choosing the exit

```mermaid
flowchart TD
  A["Counts S1–S4 received<br/>+ blocked/open for paths 1–5"] --> B{"Any OPEN path 1–4<br/>with fewer than 3 dinos?"}
  B -- yes --> L["Take the one with the fewest dinos<br/>→ 'B' light show 🌈"]
  B -- no --> T{"Tunnels (path 5)<br/>open?"}
  T -- yes --> S["Path 5<br/>→ 'D' mysterious song 🎵"]
  T -- no --> E["Least-bad open path 1–4 (3+ dinos)<br/>→ 'C' dance: being eaten 💃"]
```

Ties go to the lowest path number. A bot that never reported is never chosen. If nothing is open at all, the bot falls back to the tunnels.

### Radio protocol

Every message is **one byte**, so a message can't arrive half-received. The byte's value is a two-digit number: **tens digit = group + 4**, **ones digit = payload**.

| Sender | Meaning | Values | Example |
|---|---|---|---|
| Group 1 | dino count 0–4 | 50–54 | `53` = 3 dinos |
| Group 2 | dino count 0–4 | 60–64 | `60` = 0 dinos |
| Group 3 | dino count 0–4 | 70–74 | `72` = 2 dinos |
| Group 4 | dino count 0–4 | 80–84 | `81` = 1 dino |
| **Group 5 (us)** | chosen exit path | 91–95 | `94` = path 4 |
| **Group 5 (us)** | celebration | `B` `C` `D` | `B` = light show |

### Line following

Three QTI sensors are read as RC-decay times and thresholded to light (1) or dark (0), then packed into one state: `state = 4·L + 2·C + R`. A `switch` maps each of the 8 states to a pair of wheel commands. State `0` (all three sensors on dark) is a hash mark.

| State | Pattern | Action |
|---|---|---|
| 0 | D D D | hash mark: stop, flash, sense |
| 5 | L D L | centered: forward |
| 1 / 4 | D D L / L D D | drift left / right |
| 3 / 6 | D L L / L L D | pivot left / right |
| 2 / 7 | D L D / L L L | unexpected / line lost: stop |

---

## Verification

There's no board or game mat on GitHub, so the repo ships with ways to check the firmware on any laptop.

```bash
make -C sim          # unit tests + equivalence check
make -C sim demo     # readable play-by-play of every scenario
```

**1. Unit tests**: [`tests/test_logic.cpp`](tests/test_logic.cpp)
Tests the decision logic, the radio encoding and decoding, and the line-state mapping. It also compares `chooseExitPath()` against an independent, word-for-word model of the handout's rule on all **6⁴ count combinations × 2⁵ blocked patterns = 41,472 cases**, with 0 mismatches.

**2. Hardware simulator**: [`sim/`](sim)
A small mock of the Arduino core (`Servo`, `SoftwareSerial`, `pulseIn`, the timers, `Serial2`) with a virtual clock. Scripted scenarios supply the QTI readings along the track, PING echoes at each hash, and the other bots' radio bytes with realistic delays.

| Scenario | What it exercises | Outcome |
|---|---|---|
| `light_show` | one route blocked, a safe route exists | path 4 → light show |
| `tunnels_song` | the only safe route is blocked | path 5 → song |
| `eaten_dance` | the tunnels are blocked too | least-bad path → dance |
| `missing_bot` | a teammate never reports, plus a duplicate message and our own echo on air | waits out the 15 s window, decides with partial data |

**3. Refactor equivalence.** The original single-file competition sketch ([`archive/week5_final_single_file.ino`](archive/week5_final_single_file.ino)) and the modular firmware run through the same simulator. The full timestamped hardware traces (every servo pulse, LED write, radio byte and LCD byte, 380–537 events per run) match exactly, so the cleanup changed no behavior. Changing one 300 ms delay to 301 ms makes the check fail.

<details>
<summary><b>Sample simulator output</b> (<code>light_show</code>)</summary>

```text
[    0.173 s] SERIAL hash 1
[    1.203 s] SERIAL false at hash 1 (999.00 in)
[    1.746 s] SERIAL hash 2
[    2.746 s] SERIAL true at hash 2 (1.00 in)
   ...
[    8.014 s] XBEE rx 53 ('5')
[    8.114 s] SERIAL decoded group 1 = 3 dinos
[    8.364 s] XBEE rx 60 ('<')
[    8.464 s] SERIAL decoded group 2 = 0 dinos
[    8.914 s] XBEE rx 72 ('H')
[    9.014 s] SERIAL decoded group 3 = 2 dinos
[    9.814 s] XBEE rx 81 ('Q')
[    9.914 s] SERIAL decoded group 4 = 1 dinos
[    9.924 s] SERIAL array [S1 S2 S3 S4 S5] = [3 0 2 1 -]
[    9.924 s] SERIAL chosen path: 4
[    9.924 s] XBEE tx 94 ('^')
[   10.434 s] SERIAL celebration decided: B
[   10.434 s] XBEE tx 66 ('B')
[   17.544 s] SERVO detach pin=12
[   17.544 s] SERVO detach pin=11

finished : yes after 20.04 s simulated
LCD      : |[3 0 2 1 4]     |
```
Full output: [`docs/sample_run_light_show.txt`](docs/sample_run_light_show.txt)
</details>

---

## Engineering challenges

| Problem | Fix |
|---|---|
| **LCD lost the final array** after the celebration | `refreshArray()` re-prints it in place once a second, without clearing the screen, so there's no flicker |
| **A missing teammate could hang the run** | Bounded 15 s receive window; after it, decide with whatever data has arrived |
| **Repeated radio messages** could be double-counted | Single-byte messages; data stored by group index; each group counted once; our own `9x` bytes ignored |
| **Servos drew current after the run** | Detach both servos once the celebration ends to save battery |

### Future work
- **PING robustness:** average several readings, since the sensor arm's angle visibly changed the readings. A stiffer mount would help too.
- **QTI recovery:** auto-calibrate the dark/light threshold and search for the line instead of stopping on `LLL`.
- **Protocol hardening:** range-check payloads. Celebration letters (`'B'` = 66) currently decode as "group 2, 6 dinos". This is harmless in the current run order, because we only listen before any letter is sent, and it's pinned by a unit test.
- **More edge-case testing:** delayed bots, unexpected bytes, different sensor orientations. These are easy to add as new simulator scenarios.

---

## Hardware

Parallax CX-Bot chassis · Arduino Mega 2560 · CX-Bot shield

| Component | Pins | Notes |
|---|---|---|
| Continuous-rotation servos | 12 (L), 11 (R) | mirrored mounting: forward = 1700 / 1300 µs |
| QTI line sensors ×3 | 47, 51, 52 | RC-decay timing; > 300 µs = dark |
| PING))) ultrasonic | 50 | one pin for trigger and echo; ≤ 2 in = object |
| Onboard RGB LED | 45, 44, 46 | common anode (0 = on) |
| External RGB LED | 6, 5, 7 | breadboard, common cathode |
| XBee radio | `Serial2` | 9600 baud |
| Parallax 2×16 serial LCD + piezo | 14 (TX) | `SoftwareSerial`, transmit only |

All pins and thresholds live in [`config.h`](firmware/cornelius/config.h).

<p align="center">
  <img src="docs/images/cornelius_front.jpg" width="32%" alt="Front: QTI sensors, PING arm and XBee">
  <img src="docs/images/cornelius_top.jpg" width="32%" alt="Top: shield, breadboard with external RGB LED, and PING arm">
  <img src="docs/images/cornelius_lcd.jpg" width="32%" alt="Back: serial LCD">
</p>

---

## Repository layout

```text
firmware/cornelius/        ← open this folder in the Arduino IDE
  cornelius.ino            run state machine: setup, loop, hash handling, end of run
  config.h                 every pin, threshold and timing constant
  logic.{h,cpp}            exit-path strategy, celebration choice, radio encoding (no hardware)
  drive.{h,cpp}            servos + QTI line sensing
  sensing.{h,cpp}          PING))) time-of-flight → distance → object?
  comms.{h,cpp}            XBee receive window / transmit
  display.{h,cpp}          serial LCD team array
  leds.{h,cpp}             onboard + external RGB status LEDs
  celebrations.{h,cpp}     light show, dance, song
sim/                       mock Arduino core, scenarios, simulator, Makefile
tests/                     unit tests for logic.cpp
archive/                   the sketch as it evolved week by week (checkpoints 3 → 5)
docs/                      photos, sample simulator output
```

### Build and upload
1. Open `firmware/cornelius/cornelius.ino` in the Arduino IDE; the other files open as tabs.
2. **Tools → Board → Arduino Mega or Mega 2560.**
3. Upload. `Servo` and `SoftwareSerial` ship with the IDE.

Or from the command line:
```bash
arduino-cli compile --fqbn arduino:avr:mega firmware/cornelius
```

### Development history
The project was built up checkpoint by checkpoint. The original sketches are kept in [`archive/`](archive):

| Version | Added |
|---|---|
| `week3_checkpoint3_comms_lcd.ino` | XBee send and receive, decoding, LCD team array |
| `week4_checkpoint4_decision_celebration.ino` | the full three-way exit rule, celebrations, synchronized start |
| `week5_final_single_file.ino` | 15 s receive window, LCD keep-alive, servo detach (**competition version**) |
| `firmware/cornelius/` | same behavior as week 5, split into modules (verified by the simulator) |

---

## Team 5

**Nandini Gopalakrishnan** · **Felipe Penagos** · **Ananya Anand**

Built for the Integrated Design Challenge in Duke University's ECE 110L. The game design and course materials belong to the ECE 110 teaching team.
