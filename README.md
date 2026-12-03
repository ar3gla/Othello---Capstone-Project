# Othello+ – Reversi-ously Smart

**Course:** CECS 490A/B – Senior Capstone Design  
**Project Title:** Reversi-ously Smart  
**Author:** Alfredo Regla  
**Institution:** California State University, Long Beach  
**Hardware:** TM4C123GXL LaunchPad · 64× TCRT5000 IR Sensors · 64× WS2812B RGB LEDs · ST7735R LCD · Custom PCB

---

## Overview

An electronically enhanced physical Othello board that combines embedded systems, infrared sensing, addressable RGB LEDs, and an artificial intelligence opponent into a single standalone product. The board automatically detects piece placements, enforces all game rules, flips pieces, and tracks scores — no manual intervention required.

The system supports two gameplay modes:

| Mode | Description |
|------|-------------|
| Human vs. Human | Two players alternate turns; board enforces all Othello rules automatically |
| Human vs. AI | Embedded Minimax AI (depth-6, α-β pruning) selects moves and blinks the target LED |

---

## Hardware

| Component | Part | Quantity |
|-----------|------|----------|
| Microcontroller | TM4C123GXL LaunchPad (ARM Cortex-M4F, 80 MHz) | 1 |
| IR Sensors | TCRT5000 Reflective IR Sensor | 64 |
| RGB LEDs | WS2812B Addressable LED (5050) | 64 |
| LCD Display | ST7735R 1.8" TFT SPI (128×160) | 1 |
| Row Switching | 2N7000 N-Channel MOSFET | 8 |
| Power Supply | 5 V DC, ≥5 A | 1 |
| Enclosure | Modified wooden box, 9×9 in | 1 |
| Game Pieces | Frosted acrylic discs (×64) | 64 |
| Internal Support | Custom 3D-printed structure | 1 set |
| Custom PCB | 8×8 IR sensor board (JLCPCB) | 1 |

---

## Repository Structure

```
├── src/
│   ├── main.c                  # Game loop and system initialization
│   ├── matrix_scan.c/.h        # IR sensor matrix scanning driver
│   ├── ws2812b.c/.h            # WS2812B single-wire LED strip driver
│   ├── st7735r.c/.h            # ST7735R SPI LCD display driver
│   ├── game_logic.c/.h         # Othello rule engine (move validation, disc flip, win detection)
│   ├── minimax.c/.h            # Minimax AI with Alpha-Beta Pruning
│   ├── startup.s               # TM4C123 startup assembly
│   └── tm4c123gh6pm.h          # TM4C123 register definitions
├── simulation/
│   ├── constants.py            # Board constants and direction vectors
│   ├── game.py                 # Game logic (Python desktop validation)
│   ├── ai.py                   # Minimax + Alpha-Beta AI (Python)
│   ├── gui.py                  # Tkinter GUI for desktop play
│   └── main.py                 # Desktop simulation entry point
├── keil/
│   └── othello.uvprojx         # Keil MDK project file
├── firmware/                   # Working board firmware (see firmware/README.md)
│   ├── sensor_led_8x8/         # 8×8 sensor scan + WS2812B feedback (Keil project)
│   └── othello_tester/         # Serial tester firmware for the web tester (Keil project)
├── tools/
│   └── web_tester/             # Browser tester pages (flash + live sensor grid, Chrome/Edge)
├── hardware/
│   ├── schematics/             # KiCad schematics (.sch, .pdf exports)
│   └── pcb/                    # PCB layout files
├── cad/
│   └── (STL files, Onshape exports for 3D-printed support structure)
├── docs/
│   ├── project_report.md       # Full senior design report
│   ├── design_specifications.md
│   ├── system_architecture.md
│   └── bill_of_materials.md
└── evidence/
    ├── sprint1_led_matrix/     # Demo 1 – 2×2 IR prototype
    ├── sprint2_mechanical/     # Demo 2 – Full 8×8 sensor scan
    ├── sprint3_full_board/     # Demo 3 – LED matrix + WS2812B
    ├── sprint4_integration/    # Demo 4 – Full game logic + LCD
    ├── sprint5_final/          # Demo 5 – Human vs. AI complete
    ├── hardware_dev/           # Breadboard, PCB, soldering photos
    └── final_product/          # Final assembled board photos
```

---

## System Architecture

The TM4C123GXL is the central processor, running at 80 MHz and executing all sensing, display, game logic, and AI computation.

**Sensor Matrix (8×8)**  
Eight 2N7000 MOSFETs act as row-enable switches. The firmware asserts each row's gate sequentially and reads 8 GPIO column inputs, sampling all 64 positions per scan cycle in under 50 ms.

**RGB LED Strip**  
64 WS2812B LEDs are daisy-chained on a single GPIO data line. The firmware uses direct register writes for precise 800 ns pulse-width timing at 80 MHz. Brightness is capped at ~30% to limit current draw to ~1.2 A.

**LCD Display**  
The ST7735R communicates over SSI0/SPI (PA2=SCK, PA5=MOSI, PA3=CS, PA6=DC, PA7=RST). It shows current score and active player turn.

**AI Algorithm**  
Minimax with Alpha-Beta Pruning at depth-6. Board evaluation uses an 8×8 positional weight table (corners: +4, X-squares: −4, edges: +2, C-squares: −3) plus a mobility term weighted by 2. Move ordering applied before recursion for maximum pruning efficiency.

---

## Pin Assignments

| Signal | TM4C123 Pin | Description |
|--------|-------------|-------------|
| ROW_EN[0:7] | GPIO outputs | MOSFET gate signals (row select) |
| COL_IN[0:7] | GPIO inputs | IR sensor column reads |
| LED_DATA | GPIO output | WS2812B single-wire data |
| LCD SCK | PA2 (SSI0CLK) | SPI clock |
| LCD MOSI | PA5 (SSI0TX) | SPI data out |
| LCD CS | PA3 | Chip select |
| LCD DC | PA6 | Data/command select |
| LCD RST | PA7 | Display reset |
| MODE_BTN | GPIO input | Mode select button |
| START_BTN | GPIO input | Start game button |

---

## Power Budget

| Component | Supply | Max Current |
|-----------|--------|-------------|
| WS2812B (64 LEDs, full white) | 5 V | 3.84 A |
| WS2812B (30% brightness, typical) | 5 V | ~1.2 A |
| IR Sensors (one row active) | 5 V | ~80 mA |
| TM4C123 MCU | 3.3 V | ~100 mA |
| ST7735R LCD | 3.3 V | ~30 mA |

**Recommended supply:** 5 V, ≥5 A with 300 µF bulk capacitor on the LED rail.

---

## AI Design

The Minimax algorithm recursively evaluates game states to depth-6, pruned by Alpha-Beta. The board evaluation function in `ai.py` / `minimax.c`:

```
score = positional_weight[row][col] + 2 × (AI_moves − Human_moves)
```

Positional weights:
- Corners (+4): never flippable, highest strategic value
- X-squares (−4): diagonal to corners, most dangerous to occupy
- Edges (+2): stable after corner capture
- C-squares (−3): adjacent to corners along edges
- Interior (0–1): general interior squares

---

## Build Instructions

1. Open `keil/othello.uvprojx` in Keil MDK
2. Connect TM4C123GXL LaunchPad via USB
3. Build and flash (F7 → F8)
4. Connect 5 V external supply to LED/IR rail
5. Press MODE_BTN to select Human vs. Human or Human vs. AI
6. Press START_BTN to begin

**Python simulation (desktop):**
```bash
cd simulation
pip install pygame tkinter
python main.py
```

---

## Development Timeline

| Sprint | Deliverable |
|--------|-------------|
| Sprint 1 | 2×2 IR sensor prototype – piece detection via UART |
| Sprint 2 | Full 8×8 sensor matrix scan |
| Sprint 3 | WS2812B LED strip control with game-state color mapping |
| Sprint 4 | Complete Human vs. Human game with LCD score display |
| Sprint 5 | Human vs. AI with Minimax at depth-6 |
