# Othello+ – Reversi-ously Smart

**Course:** CECS 490A/B – Senior Capstone Design  
**Project Title:** Reversi-ously Smart  
**Author:** Alfredo Regla  
**Institution:** California State University, Long Beach  
**Hardware:** TM4C123GXL LaunchPad · 64× TCRT5000 IR Sensors · 64× WS2812B RGB LEDs · Custom PCB

---

## Overview

An electronic Othello board. 64 infrared sensors under the playing surface
detect where pieces sit, and 64 RGB LEDs under the same squares show each
piece's color, the legal moves and the AI's moves. The board plays a full game
of Othello, human against a Minimax AI, with no PC attached.

## Project status

| Part | Status |
|------|--------|
| 8×8 IR sensor scan (all 64 cells, through the 6.35 mm wood cover) | **Working** |
| Per-cell voltage detection with automatic calibration at power-up | **Working** |
| Hand filter (ignores a hand over the board) | **Working** |
| Othello rules: legal moves, flips, passes, game over | **Working** |
| Human vs. AI (Minimax with α-β pruning) | **Working** |
| ST7735R score display | Planned |

---

## Playing a game

1. Take every piece off the board and press **RESET**. The LEDs turn **blue**
   for about a second while the sensors calibrate. Keep hands away.
2. The four center cells blink. Put a piece on each one.
3. **Your turn (purple, you move first):** your legal moves glow dim yellow.
   Place a piece on one of them.
4. **AI's turn (green):** the AI thinks for about a second, then its cell
   blinks green. Place a piece there for it.
5. After every move, the pieces that changed color blink for about a second.
6. A player with no legal move passes automatically. When neither player can
   move, the winner's pieces blink. Press **RESET** for a new game.

| LED | Meaning |
|-----|---------|
| Purple | Human piece |
| Green | AI piece |
| Dim yellow | Legal move for the human |
| Blinking green | Where the AI wants its piece |
| Blinking red | A piece on a cell where it does not belong |

The sensors only tell whether a cell holds a piece, not its color, so the
game remembers every piece's color and shows it on the LED under that cell.

**SW1** accepts the AI's move without a piece, for a cell whose sensor does
not detect.

---

## How it works

`src/main.c` calibrates once at power-up, then runs this loop about 30 times a
second:

1. **Scan** (`Matrix_Scan`, about 32 ms). Each row of IR emitters is turned on
   in turn. Every column is read with the ADC with all emitters off and again
   with the row on. The difference is the cell's signal, so steady room light
   cancels out.
2. **Detect.** At power-up each cell records its own empty signal. A cell
   holds a piece when its signal rises above that by more than its own
   threshold: 50 % of the rise it showed with a piece (table `PieceRiseMV` in
   `GPIO.c`, measured on this board), at least 150 mV. It turns off again
   below 30 %. Two scans in a row must agree.
3. **Hand filter.** A new piece only counts after it stays on for 8 scans
   (about 0.27 s), and nothing new counts while more than 2 new cells are on
   at once.
4. **Game step** (`Othello_Step`). The game checks the detected pieces against
   the board it remembers and moves on to the next turn.
5. **Draw.** Every cell's color goes to the LED strip.

### AI

Minimax with alpha-beta pruning, 4 moves ahead (`AI_DEPTH` in `Othello.h`;
5–6 plays stronger but can take several seconds per move). Board evaluation:

```
score = sum of positional weights (AI pieces − human pieces)
      + 2 × (AI legal moves − human legal moves)
```

A finished game scores ±1000 per piece of difference. Positional weights:
corners +4, X-squares −4, edges +2, C-squares −3, interior 0–1:

```
 4  -3   2   1   1   2  -3   4
-3  -4  -1  -1  -1  -1  -4  -3
 2  -1   1   0   0   1  -1   2
 1  -1   0   1   1   0  -1   1
 1  -1   0   1   1   0  -1   1
 2  -1   1   0   0   1  -1   2
-3  -4  -1  -1  -1  -1  -4  -3
 4  -3   2   1   1   2  -3   4
```

---

## Hardware

| Component | Part | Quantity |
|-----------|------|----------|
| Microcontroller | TM4C123GXL LaunchPad (ARM Cortex-M4F, 80 MHz) | 1 |
| IR Sensors | TCRT5000 Reflective IR Sensor | 64 |
| RGB LEDs | WS2812B Addressable LED (5050) | 64 |
| Row Switching | IRLZ44N logic-level N-channel MOSFET | 8 |
| Power | 12 V adapter into an LM2596 buck converter set to 4.0 V | 1 |
| Cover | 6.35 mm (1/4 in) wood over the sensors | 1 |
| Game Pieces | Frosted acrylic discs | 64 |
| Custom PCB | 8×8 IR sensor board (JLCPCB) | 1 |

- IR emitters use 330 Ω resistors and the columns 10 kΩ pull-ups.
- The LED data comes straight from PA2 (3.3 V), with no level shifter. That is
  why the LEDs run at 4.0 V: a WS2812B needs its data to reach about 70 % of
  its supply, which 3.3 V does not do at 5 V.
- The column pins are read as analog inputs, so they must never go above
  3.3 V.

## Pin assignments

| Signal | TM4C123 Pins |
|--------|--------------|
| Rows r1–r8 (MOSFET gates) | PB0, PB1, PB2, PB3, PB4, PB5, PE2, PE3 |
| Columns c1–c8 (sensor outputs, ADC) | PD0, PD1, PD2, PD3, PE0, PE4, PE5, PE1 |
| Column ADC channels c1–c8 | AIN7, AIN6, AIN5, AIN4, AIN3, AIN9, AIN8, AIN2 |
| LED data | PA2 |
| SW1 (confirm AI move) | PF4 |
| Serial output (off by default) | PA0, PA1 (UART0, 115200) |
| Not used | PB6, PB7 (tied to PD0/PD1 on the LaunchPad through R9/R10) |

LEDs are numbered in a snake down the columns: column 1 runs down (LEDs 0–7),
column 2 runs back up (8–15), and so on. The table is `SensorToLED` in `main.c`.

---

## Repository structure

```
├── src/                        # Board firmware (Keil MDK project)
│   ├── othello.uvprojx         # Keil project – open this
│   ├── main.c                  # Startup, scan loop, hand filter, LED drawing
│   ├── Othello.c/.h            # Game rules, turn flow and Minimax AI
│   ├── GPIO.c/.h               # Sensor matrix: rows, ADC columns, calibration, thresholds
│   ├── WS2812.c/.h             # WS2812B driver on PA2 (cycle-counter timed)
│   ├── PLL.c/.h                # 80 MHz clock, cycle counter, Delay_us
│   ├── startup.s               # TM4C123 startup code (4 KB stack for the AI)
│   └── tm4c123gh6pm.h          # TM4C123 register definitions
├── testing/                    # Every test program I used while building the board
├── hardware/
│   └── schematics/             # Board schematic, LaunchPad pins, regulator
├── docs/
│   └── project_report.md       # Senior design report
└── evidence/                   # Development photos
```

---

## Testing code

The `testing/` folder has every test program I wrote while building the board,
in the order I used them. Each file starts with a short comment saying what it
was for.

| Folder | What it is |
|--------|------------|
| `01_2x2_4x4_led_sensor_test/` | First LED + IR sensor test (Keil). Started on a 2×2 grid, then 4×4 |
| `02_board_tester_keil/` | Board tester firmware. Takes commands from the web tester over USB serial |
| `03_web_testers/` | Web tester pages, v6 to v14. Open in Chrome or Edge and connect to the LaunchPad |
| `04_firmware_test_versions/` | All 19 firmware versions I saved while tuning the sensors and adding the game. Most folders only have the files that changed; the rest come from `src/` |
| `05_voltage_viewer/` | Page that shows every cell's empty value, threshold and live voltage |
| `06_pc_tests/` | Tests that run on a PC with gcc (rules, AI time limits, game flow). They were written against the team repo's `firmware/` folder |

---
## Building and flashing

1. Open `src/othello.uvprojx` in Keil uVision 5 (ARM Compiler 6, device TM4C123GH6PM).
2. In **Options for Target > Debug**, select **Stellaris ICDI** (debugger
   settings are not stored in the repo).
3. Connect the LaunchPad's debug USB port and the board supply.
4. Build with **F7**, flash with **F8**, then press reset with the board empty.

**Keep C/C++ optimization at -O2.** The WS2812B driver times each LED bit in
software. At -O0 the loop is too slow and the strip shows white or wrong colors.

---

## Tuning

| Setting | File | Default | What it does |
|---------|------|---------|--------------|
| `SETTLE_US` / `GAP_US` | `GPIO.h` | 2000 / 2000 | Emitter on / off time per row. `PieceRiseMV` was measured at these values |
| `ON_PERCENT` / `OFF_PERCENT` | `GPIO.h` | 50 / 30 | Share of each cell's measured rise needed to turn on / stay on |
| `MIN_RISE_MV` | `GPIO.h` | 150 | Smallest threshold, above the ~100 mV scan-to-scan noise |
| `ADC_AVG` | `GPIO.h` | 4 (16×) | ADC hardware averaging |
| `HOLD_SCANS` / `HAND_CELLS` | `main.c` | 8 / 2 | Hand filter |
| `AI_DEPTH` | `Othello.h` | 4 | AI search depth |
| `REPORT` | `main.c` | 0 | 1 = send every cell's values over the USB serial port for tuning |

## Notes from testing

- **Supply voltage and timing are part of the calibration.** The thresholds
  were measured at 4.0 V and 2000 / 2000 µs. Changing either one changes every
  cell's signal and needs a new measurement.
- **Strong IR light** (sunlight, halogen or incandescent lamps) can saturate
  the sensors. LED and fluorescent room lights are fine.
- **r2c6** reads near the top of its range even when empty, so it does not
  detect pieces (use SW1 when the AI picks it). **r2c2** has no measured
  threshold yet and uses the default.

---

## Development timeline

| Sprint | Deliverable |
|--------|-------------|
| Sprint 1 | 2×2 IR sensor prototype – piece detection via UART |
| Sprint 2 | Full 8×8 sensor matrix scan |
| Sprint 3 | WS2812B LED feedback under each detected piece |
| Sprint 4 | Per-cell calibrated detection and hand filter |
| Sprint 5 | Human vs. AI with Minimax and alpha-beta pruning |
