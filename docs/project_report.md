# Reversi-ously Smart – Senior Design Report

**Course:** CECS 490A/B – Senior Capstone Design  
**Project Title:** Reversi-ously Smart  
**Institution:** California State University, Long Beach  
**Author:** Alfredo Regla

---

## 1. Project Overview

### 1.1 Introduction

Othello, also known as Reversi, is a classic two-player strategy board game played on an 8×8 grid. Players take turns placing black or white discs on the board; whenever a newly placed disc traps one or more of the opponent's discs in a straight line, those discs are flipped to the placing player's color. The player with the most discs when neither player can move wins.

Despite the game's enduring popularity, the traditional physical board has several limitations:
- Beginners have no visual guidance about which moves are legal
- Players must manually flip discs after every move, causing errors
- No automatic rule enforcement — illegal moves can go unnoticed
- No way to practice against a computer opponent

### 1.2 Problem Statement

The Othello+ project addresses these shortcomings by building an interactive, electronically enhanced Othello board with automatic piece detection, rule enforcement, score tracking, and an embedded AI opponent.

### 1.3 Project Objectives

- Integrate an 8×8 infrared sensor matrix, 64 individually addressable RGB LEDs, an LCD display, and embedded game logic into a single interactive system
- Automatically detect game piece placements, validate player moves, update piece ownership, and maintain accurate scores
- Support both Human vs. Human and Human vs. AI gameplay
- Develop a mechanically reliable physical structure housing all electronic components
- Run an embedded Minimax AI opponent capable of competitive play

### 1.4 Development Phases

**CECS 490A** – Research, theoretical design, component selection, circuit planning, and software development. Major accomplishment: Othello game logic and AI algorithm fully developed and validated in Python.

**CECS 490B** – Physical implementation and system integration. Completed: main circuit, sensor/LED matrix, wooden board, acrylic pieces, embedded C firmware, custom 3D-printed internal support structure.

---

## 2. Customer Needs

### 2.1 Minimum Needs
- Automatic piece detection across all 64 squares
- Visual feedback showing each player's disc color
- Full rule enforcement including move validation and automatic disc flipping
- Human vs. Human gameplay support
- Score and active player turn display

### 2.2 Assumed Needs
- Reliable operation for a full game session without failure
- Accurate sensor detection — no missed or false placements
- Stable power management for 64 LEDs plus MCU logic
- Sturdy physical enclosure for normal game use

### 2.3 Unrecognized Needs
- AI gameplay mode using Minimax algorithm
- Blinking LED feedback indicating the AI's chosen move
- MOSFET row-enable matrix scanning for GPIO pin efficiency
- Ambient light interference protection in the IR sensor array

---

## 3. Design Specifications

| Specification | Target | Verification |
|--------------|--------|--------------|
| Piece detection accuracy | ≥99% across all 64 squares | 10 placements per cell |
| Board scan cycle | ≤50 ms for full 8×8 matrix | Oscilloscope measurement |
| LED color accuracy | Correct within 1 scan cycle | Visual inspection |
| Move validation | 100% rule enforcement | Edge-case testing |
| AI response time | ≤3 seconds per turn | Stopwatch measurement |
| Score display refresh | Within 1 scan cycle | Visual verification |
| GPIO usage (sensor matrix) | ≤12 pins total | Schematic pin count |
| Logic operating voltage | 3.3 V ±5% | Multimeter |
| LED/IR supply voltage | 5.0 V ±5% | Multimeter |
| LED power (worst case) | ≤3.5 A at full brightness | Current measurement |
| Enclosure durability | Withstands normal gameplay | Physical stress test |
| Game mode selection | 1 button press | Functional test |

### 3.1 Final Hardware Specifications

| Component | Final Specification |
|-----------|-------------------|
| Microcontroller | TM4C123GXL |
| Playing grid | 8×8 matrix (64 positions) |
| IR sensors | 64× TCRT5000 |
| RGB LEDs | 64× WS2812B addressable |
| Display | ST7735R 1.8" TFT LCD |
| Input power | 5 V DC |
| Logic voltage | 3.3 V DC |
| Push buttons | 2 (mode select, start) |
| Gameplay modes | Human vs. Human, Human vs. AI |
| AI algorithm | Minimax with Alpha-Beta Pruning |

### 3.2 Final Mechanical Specifications

| Component | Final Specification |
|-----------|-------------------|
| Board dimensions | ~9 × 9 inches |
| Primary material | Wood |
| Game piece material | Frosted acrylic |
| Game piece diameter | ~bottle cap diameter |
| Internal support | Custom 3D-printed (FDM) |
| Configuration | Modular 4-piece structure |

---

## 4. System Architecture

### 4.1 Overview

The core is the TM4C123GXL LaunchPad running at 80 MHz, executing all game logic, sensor scanning, LED control, and AI computation in a continuous polling loop.

### 4.2 IR Sensor Matrix

64 TCRT5000 sensors arranged in an 8×8 grid beneath the playing surface. Eight 2N7000 N-channel MOSFETs function as row-enable switches. The firmware sequentially asserts each row's MOSFET gate and reads 8 GPIO column inputs, scanning all 64 positions per cycle in under 50 ms. Equivalent to keyboard matrix scanning.

### 4.3 RGB LED Strip

64 WS2812B LEDs daisy-chained on a single GPIO data line. The WS2812B protocol uses pulse-width modulation: logical 1 = 800 ns high + 450 ns low; logical 0 = 400 ns high + 850 ns low. Firmware uses direct register writes at 80 MHz for precise timing. Brightness limited to ~30% in firmware, reducing typical current to ~1.2 A.

### 4.4 LCD Display

ST7735R 1.8" TFT communicates over SSI0/SPI (128×160, RGB565). Displays current score, active player, and game-over result. Pre-computed glyph pixel data written to display regions — no full graphics library required.

### 4.5 Signal Flow

1. System initializes MCU and all hardware
2. Player selects gameplay mode via MODE_BTN
3. START_BTN initiates selected mode
4. MOSFET row switching activates sensor rows sequentially
5. Column GPIO inputs sampled → 64-element occupancy array updated
6. Firmware compares detected state to internal board representation
7. Game logic validates move legality
8. Valid move: internal board state updated, disc flips calculated
9. WS2812B strip updated with new player colors
10. LCD refreshed with score and turn information
11. In AI mode: Minimax selects move, target LED blinks at 1 Hz
12. Loop repeats until game-over condition

---

## 5. Circuit Design

### 5.1 IR Sensor Circuit

Each TCRT5000 has a 100 Ω series resistor on the LED side (5 V rail, ~43 mA forward current). The phototransistor uses a 4.7 kΩ collector resistor, producing output swing from ~5 V (no piece) to below 1 V (piece present) — over 1 V noise margin for reliable GPIO thresholding.

### 5.2 MOSFET Row Switching

2N7000 N-channel MOSFETs driven by 3.3 V gate signals from TM4C123 GPIO. At 3.3 V Vgs, Rds(on) ≈ 5 Ω, voltage drop <0.5 V at <100 mA per row. Switching transition <1 µs — no interference with scan timing.

### 5.3 Power Distribution

- **5 V rail:** WS2812B LEDs + IR sensor rows (via MOSFETs)
- **3.3 V rail:** TM4C123 logic, ST7735R LCD (from LaunchPad onboard regulator)
- **Recommended:** 300 µF bulk capacitor on 5 V rail near LED strip input to suppress transient spikes

### 5.4 Microcontroller Pin Assignments

| Signal | TM4C123 Pin | Description |
|--------|-------------|-------------|
| ROW_EN[0:7] | GPIO outputs | MOSFET gate (row select) |
| COL_IN[0:7] | GPIO inputs | IR sensor column reads |
| LED_DATA | GPIO output | WS2812B data line |
| LCD SCK | PA2 (SSI0CLK) | SPI clock |
| LCD MOSI | PA5 (SSI0TX) | SPI data |
| LCD CS | PA3 | Chip select |
| LCD DC | PA6 | Data/command |
| LCD RST | PA7 | Reset |
| MODE_BTN | GPIO input | Mode selection |
| START_BTN | GPIO input | Game start |

---

## 6. AI Implementation

### 6.1 Algorithm

Minimax with Alpha-Beta Pruning at depth-6. The algorithm recursively explores game states, evaluating leaf nodes with a static board evaluation function and propagating scores upward.

### 6.2 Board Evaluation Function

```
score = positional_weight[row][col] + 2 × (AI_valid_moves − Human_valid_moves)
```

**Positional weight table:**

| Square Type | Weight | Reason |
|------------|--------|--------|
| Corners | +4 | Never flippable — highest strategic value |
| X-squares | −4 | Diagonal to corners — gifts corner to opponent |
| Edges | +2 | Stable after corner is captured |
| C-squares | −3 | Adjacent to corners along edges |
| Interior | 0–1 | General interior squares |

### 6.3 Alpha-Beta Pruning

Maintains alpha (best maximizing score) and beta (best minimizing score). Prunes branch when beta ≤ alpha. Move ordering by positional weight before recursion maximizes early pruning.

### 6.4 Development Process

The AI was developed and validated in Python first (5 modules: `constants.py`, `game.py`, `ai.py`, `gui.py`, `main.py`) with a Tkinter GUI for interactive testing. After validation, the algorithm was translated to C for the TM4C123 firmware. AI response time: ~1–2 seconds per turn at depth-6 on the embedded target.

---

## 7. Software Architecture

### 7.1 Firmware Modules

| Module | File | Description |
|--------|------|-------------|
| Main loop | `main.c` | Game loop, initialization, mode management |
| Sensor scan | `GPIO.c/.h` | MOSFET row switching + GPIO column reads |
| LED driver | `WS2812.c/.h` | Single-wire WS2812B pulse-width protocol |
| Clock | `PLL.c/.h` | 80 MHz clock, cycle counter, microsecond delay |
| LCD driver | `st7735r.c/.h` | SPI communication + score rendering |
| Game engine | `game_logic.c/.h` | Move validation, disc flipping, win detection |
| AI engine | `minimax.c/.h` | Minimax + Alpha-Beta, board evaluation |

### 7.2 Main Loop Operation

1. Call matrix scan → update 64-element occupancy array
2. Compare to internal board state → detect new placement
3. Validate move via game logic
4. On valid move: update board state, calculate flips, update LED strip
5. Refresh LCD with score and turn
6. In AI mode: run Minimax → blink target LED → wait for human to place piece
7. Check game-over condition → display result if complete

---

## 8. Mechanical Design

### 8.1 Enclosure

Modified off-the-shelf wooden box (~9×9 in). Top surface has 8×8 square recesses sized for frosted acrylic game pieces. Interior houses custom PCB, LED strip, TM4C123 LaunchPad, and power wiring. Face cutouts for LCD and buttons.

### 8.2 3D-Printed Internal Support

Custom modular 4-piece FDM structure designed in Onshape and printed with Bambu Studio. Aligns all 64 sensor/LED positions beneath the playing grid, organizes soldered circuitry, and facilitates assembly. Multiple design iterations throughout CECS 490B.

### 8.3 Game Pieces

Frosted acrylic discs, ~bottle-cap diameter and two bottle caps thick. Acrylic diffuses the WS2812B LED light, creating a clean visual display of player color without direct LED glare.

---

## 9. Hardware Development Timeline

| Sprint | Demo | Deliverable |
|--------|------|-------------|
| Sprint 1 | Demo 1 | 2×2 IR sensor prototype; correct occupancy via UART |
| Sprint 2 | Demo 2 | Full 8×8 sensor matrix — all 64 positions read correctly |
| Sprint 3 | Demo 3 | WS2812B full LED strip control; player colors + AI blink |
| Sprint 4 | Demo 4 | Complete Human vs. Human game; LCD score + win detection |
| Sprint 5 | Demo 5 | Human vs. AI, Minimax depth-6, full game playthrough |

---

## 10. Testing and Validation

### 10.1 Sensor Matrix

Reliable detection confirmed across all 64 positions during full gameplay sessions. MOSFET row switching validated — no cross-talk between rows.

### 10.2 LED Strip

Correct player colors displayed after every move. AI-mode blinking (1 Hz) confirmed at target square. Brightness limiting confirmed — no thermal or power issues.

### 10.3 AI Performance

AI consistently captured corners when available, avoided X-squares, and selected moves limiting human mobility — consistent with evaluation function design intent. Response time: ~1–2 seconds at depth-6.

### 10.4 Full System

Complete Human vs. Human and Human vs. AI games played successfully without game state errors, missed detections, or software crashes.

| Specification | Result |
|--------------|--------|
| Piece detection | Reliable across all 64 positions |
| LED color accuracy | Correct — verified visually |
| Move validation | 100% rule enforcement confirmed |
| AI response time | ~1–2 seconds (target: ≤3 s) ✓ |
| Score display | Updates correctly after every move |
| Mode selection | Single button press — confirmed |
| Full game reliability | Complete gameplay demonstrated ✓ |

---

## 11. Circuit Simulations

### 11.1 IR Sensor (LTspice)

Phototransistor collector resistor swept 1 kΩ–10 kΩ. 4.7 kΩ selected: output swings from ~5 V (no piece) to below 1 V (piece present), giving >1 V noise margin.

### 11.2 MOSFET Switch (LTspice)

2N7000 simulated as low-side switch at 3.3 V gate drive. Rds(on) ≈ 5 Ω at <100 mA — voltage drop <0.5 V. Switching transition <1 µs.

---

## 12. Bill of Materials

| Part | Description | Qty | Est. Cost |
|------|-------------|-----|-----------|
| TM4C123GXL | ARM Cortex-M4F LaunchPad | 1 | $12.99 |
| WS2812B strip | 64-cell addressable RGB LED | 1 | ~$8.00 |
| TCRT5000 | Reflective IR sensor | 64 | ~$16.00 |
| 2N7000 | N-channel MOSFET | 8 | ~$1.20 |
| ST7735R | 1.8" TFT SPI LCD | 1 | ~$4.00 |
| Push button | Momentary, through-hole | 2 | ~$0.60 |
| Resistors 10 kΩ | Pull-down / current limit | ~20 | ~$0.20 |
| Decoupling caps 0.1 µF | Bypass capacitors | ~15 | ~$0.15 |
| Frosted acrylic discs | Custom cut game pieces | 64 | ~$12.80 |
| Wooden box enclosure | Modified off-the-shelf | 1 | ~$20.00 |
| Custom sensor PCB | 8×8 IR sensor board (JLCPCB) | 1 | ~$15.00 |
| 5 V power supply | USB or wall adapter, ≥5 A | 1 | ~$10.00 |
| **Total** | | | **~$101** |

---

## 13. References

1. Texas Instruments. *TM4C123GH6PM Microcontroller Data Sheet.* 2014.
2. Worldsemi. *WS2812B Intelligent Control LED Data Sheet.* 2016.
3. Sitronix. *ST7735R 132RGB×162dot TFT Controller/Driver.* 2010.
4. Vishay. *TCRT5000 Reflective Optical Sensor Data Sheet.* 2009.
5. ON Semiconductor. *2N7000 N-Channel MOSFET Data Sheet.* 2002.
6. Russell, S. and Norvig, P. *Artificial Intelligence: A Modern Approach, 4th ed.* Pearson, 2020.
7. World Othello Federation. *Official Rules of Othello.* https://www.worldothello.org/about/about-othello/othello-rules/official-rules/english
