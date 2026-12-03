# Web tester

Single-file web pages for testing the board from a laptop. Each page has its
firmware built in: **Upload program** flashes it through the LaunchPad's debug
USB port (WebUSB), and **Connect** opens the serial link (Web Serial).
Open them in **Chrome or Edge**, and close Keil first.

| File | Firmware | Notes |
|---|---|---|
| `othello_tester_8x8_v10.html` | v10 | The version used on the board. Live sensor grid, raw readings, LED finder, LED order options, scan timing (`Y` command). Turns on the internal column pull-ups. **Do not click "Start live voltages" while the column pull-ups are on 5 V**: it switches the pins to analog mode, which is rated only to about 3.6 V. |
| `othello_tester_8x8_v11_5v_filtered.html` | v11 (`firmware/othello_tester`) | Experimental. Internal pull-ups off, live voltages disabled, majority-vote reads and an on/off filter with a "Scan filter" panel (`F` command). Was less reliable than v10 on the board with the wood cover. |

LED numbering (default "Snake by columns"): column 1 runs down (LEDs 1-8),
column 2 runs back up (9-16), and so on.
