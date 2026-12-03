# Othello+ – Reversi-ously Smart

**Course:** CECS 490A/B – Senior Capstone Design  
**Project Title:** Reversi-ously Smart  
**Author:** Alfredo Regla  
**Institution:** California State University, Long Beach  
**Hardware:** TM4C123GXL LaunchPad · 64× TCRT5000 IR Sensors · 64× WS2812B RGB LEDs · Custom PCB

---

## Overview

An electronic Othello board. 64 infrared sensors under the playing surface
detect where pieces sit, and 64 RGB LEDs under the same squares show what the
board sees. The final goal is a standalone game that enforces the rules, flips
pieces, keeps score and offers a Minimax AI opponent.

## Project status

| Part | Status |
|------|--------|
| 8×8 IR sensor scan (all 64 cells, through the 6.35 mm wood cover) | **Working** – `src/` |
| WS2812B LED feedback (lights the LED under each detected piece) | **Working** – `src/` |
| Browser tester (flash + live sensor grid over USB) | **Working** – `tools/web_tester/` |
| Othello rule engine | Planned – `src/game_logic.*` (interface only) |
| Minimax AI with α-β pruning | Planned – `src/minimax.*` (weight table only) |
| ST7735R score display | Planned – `src/st7735r.*` (interface only) |
| Python desktop simulation | Planned – `simulation/` (skeleton) |

---

## What the firmware does now

`src/main.c` runs this loop:

1. Blink every LED blue for 400 ms at startup as an LED check.
2. Scan all 8 rows of the sensor matrix (about 32 ms).
3. If any cell changed, light the LED under each detected cell purple
   (100, 0, 100) and turn the others off. The strip is only rewritten when
   something changes.
4. Wait 20 ms and scan again.

A cell has to read the same on two scans in a row before it changes, which
filters out single bad reads.

---

## Hardware

| Component | Part | Quantity |
|-----------|------|----------|
| Microcontroller | TM4C123GXL LaunchPad (ARM Cortex-M4F, 80 MHz) | 1 |
| IR Sensors | TCRT5000 Reflective IR Sensor | 64 |
| RGB LEDs | WS2812B Addressable LED (5050) | 64 |
| Row Switching | IRLZ44N logic-level N-channel MOSFET | 8 |
| LED Level Shifter | 74AHCT125 (3.3 V → 5 V data) | 1 |
| Power Supply | 5 V DC, ≥5 A | 1 |
| Cover | 6.35 mm (1/4 in) wood over the sensors | 1 |
| Game Pieces | Frosted acrylic discs | 64 |
| Custom PCB | 8×8 IR sensor board (JLCPCB) | 1 |

Everything except the LaunchPad runs on 5 V: LEDs, level shifter, IR emitters
(330 Ω each) and the 10 kΩ column pull-ups.

## Pin assignments

| Signal | TM4C123 Pins |
|--------|--------------|
| Rows r1–r8 (MOSFET gates) | PB0, PB1, PB2, PB3, PB4, PB5, PE2, PE3 |
| Columns c1–c8 (sensor outputs) | PD0, PD1, PD2, PD3, PD6, PD7, PF0, PE1 |
| LED data (through the 74AHCT125) | PA2 |
| Not used | PB6, PB7 (tied to PD0/PD1 on the LaunchPad through R9/R10), PD4, PD5 |

PD7 and PF0 are locked at reset; the firmware unlocks them.

LEDs are numbered in a snake down the columns: column 1 runs down (LEDs 0–7),
column 2 runs back up (8–15), and so on. The table is `SensorToLED` in `main.c`.

---

## Repository structure

```
├── src/                        # Board firmware (Keil MDK project)
│   ├── othello.uvprojx         # Keil project – open this
│   ├── main.c                  # Scan loop and sensor-to-LED mapping
│   ├── GPIO.c/.h               # 8×8 sensor matrix: row drive, column read, debounce
│   ├── WS2812.c/.h             # WS2812B driver on PA2 (cycle-counter timed)
│   ├── PLL.c/.h                # 80 MHz clock, cycle counter, Delay_us
│   ├── startup.s               # TM4C123 startup code
│   ├── tm4c123gh6pm.h          # TM4C123 register definitions
│   ├── game_logic.c/.h         # (planned) Othello rule engine
│   ├── minimax.c/.h            # (planned) Minimax AI
│   └── st7735r.c/.h            # (planned) LCD driver
├── firmware/
│   └── othello_tester/         # Serial tester firmware for the web tester (Keil project)
├── tools/
│   └── web_tester/             # Browser tester pages (Chrome/Edge)
├── simulation/                 # (planned) Python desktop version of the game
├── hardware/
│   └── schematics/             # Board schematic, LaunchPad pins, regulator/buffer
├── docs/
│   └── project_report.md       # Senior design report
└── evidence/                   # Development photos
```

---

## Building and flashing

1. Open `src/othello.uvprojx` in Keil uVision 5 (ARM Compiler 6, device TM4C123GH6PM).
2. In **Options for Target > Debug**, select **Stellaris ICDI** (debugger
   settings are not stored in the repo).
3. Connect the LaunchPad's debug USB port and the 5 V supply.
4. Build with **F7**, flash with **F8**, then press reset.

**Keep C/C++ optimization at -O2.** The WS2812B driver times each LED bit in
software. At -O0 the loop is too slow and the strip shows white or wrong colors.

---

## Notes from testing

- **Internal column pull-ups are on.** With the wood cover, turning them off
  made every cell detect. Because the external pull-ups go to 5 V, a small
  current (about 0.5 mA in total) flows into the chip's 3.3 V rail.
- **Never put the column pins in analog mode** while the pull-ups are on 5 V
  (the analog inputs are rated to about 3.6 V).
- **LED brightness is kept low** (100, 0, 100). A full bright board draws over
  1 A, and that current through the shared ground can shift the column levels.
- **Frosted acrylic through 6.35 mm of wood** sometimes needs pressure to
  detect. Matte white bottoms on the pieces, white translucent acrylic, or
  windows cut in the wood over each sensor fix this.

---

## AI design (planned)

Minimax with Alpha-Beta Pruning at depth 6. Board evaluation:

```
score = positional_weight[row][col] + 2 × (AI_moves − Human_moves)
```

Positional weights: corners +4, X-squares −4, edges +2, C-squares −3,
interior 0–1. The table is already in `src/minimax.c` and `simulation/ai.py`.

---

## Development timeline

| Sprint | Deliverable |
|--------|-------------|
| Sprint 1 | 2×2 IR sensor prototype – piece detection via UART |
| Sprint 2 | Full 8×8 sensor matrix scan |
| Sprint 3 | WS2812B LED feedback under each detected piece |
| Sprint 4 | Human vs. Human game with score display |
| Sprint 5 | Human vs. AI with Minimax at depth 6 |
