# Firmware

The main board firmware is in [`../src`](../src) (open `src/othello.uvprojx`).
This folder holds extra firmware used for testing.

| Folder | What it does |
|---|---|
| `othello_tester/` | Tester firmware (v11) for the web page in `tools/web_tester/`. Talks over the USB serial port (115200 8N1) and takes one-letter commands (see `Commands.h`). Internal column pull-ups are off and the `V` (live voltage) command is disabled, because analog mode is unsafe with the column pull-ups on 5 V. |

## Building

1. Open `othello_tester/othello_tester.uvprojx` in Keil uVision 5 (ARM Compiler 6, device TM4C123GH6PM).
2. In **Options for Target > Debug**, select **Stellaris ICDI**.
3. Build with **F7**, flash with **F8**.

**Keep C/C++ optimization at -O2**, the same as the main firmware: the WS2812B
driver is timed in software and fails at -O0.

Pins, wiring and test notes are in the main [README](../README.md).
