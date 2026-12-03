# Firmware

Keil MDK v5 projects for the TM4C123GXL LaunchPad that drive the 8x8 IR sensor
matrix and the 64 WS2812B LEDs.

| Folder | What it does |
|---|---|
| `sensor_led_8x8/` | Standalone board firmware. Scans all 64 sensors and lights the LED under every cell that detects a piece. No PC needed. **This is the version that works on the board.** |
| `othello_tester/` | Tester firmware (v11) for the web page in `tools/web_tester/`. Talks over the USB serial port (115200 8N1) and takes one-letter commands (see `Commands.h`). |

## Pins

| Signal | Pins |
|---|---|
| Rows r1-r8 (MOSFET gates) | PB0, PB1, PB2, PB3, PB4, PB5, PE2, PE3 |
| Columns c1-c8 (sensor outputs) | PD0, PD1, PD2, PD3, PD6, PD7, PF0, PE1 |
| LED data (through a 74AHCT125 level shifter) | PA2 |
| Not used | PB6, PB7 (tied to PD0/PD1 on the LaunchPad through R9/R10), PD4, PD5 |

PD7 and PF0 are locked at reset; the firmware unlocks them.

## Building

1. Open the `.uvprojx` file in Keil uVision 5 (ARM Compiler 6, device TM4C123GH6PM).
2. In **Options for Target > Debug**, select **Stellaris ICDI** (the `.uvoptx`
   debugger settings are not stored in the repo).
3. Build with **F7**, flash with **F8**.

**Keep C/C++ optimization at -O2.** The WS2812B driver times each LED bit in
software with the cycle counter. At -O0 the loop is too slow and uneven, and
the strip shows white or wrong colors.

## Notes from testing on the board

- **Power:** LEDs, level shifter, emitters and the 10k column pull-ups all run
  on 5 V. Emitters use 330 ohm resistors (about 11.5 mA each).
- **Internal column pull-ups are on** in `sensor_led_8x8`, the same as the v10
  web tester. With the 6.35 mm wood cover, turning them off made the wood's own
  reflection light every cell. Because the external pull-ups go to 5 V, a small
  current (about 0.5 mA in total) flows into the chip's 3.3 V rail.
- **Never use analog mode on the columns** while the pull-ups are on 5 V. The
  `V` command is disabled in `othello_tester` for that reason.
- **Detection through the wood:** frosted acrylic pieces on 6.35 mm of wood
  sometimes need pressure to detect. Matte white bottoms on the pieces, white
  translucent acrylic, or windows cut in the wood over each sensor fix this.
- **LED timing:** 0 bit about 300 ns, 1 bit about 700 ns (plus loop overhead),
  1.25 us bit period. The strip is only rewritten when a cell changes.
