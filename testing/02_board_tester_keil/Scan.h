// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: scan functions.

// File name: Scan.h
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Public interface for the sensor matrix scan. Declares the matrix size, the
// scan timing, the debounced detection grid and the raw readings used by the
// serial diagnostics, plus the routines that run and restart the scan.

#ifndef SCAN_H
#define SCAN_H

#include <stdint.h>

extern uint8_t  NumRows, NumCols;   // matrix size, 1..8 each
extern uint32_t SettleUs;           // row on -> read, in us
extern uint32_t GapUs;              // all rows off before each row, in us
extern uint8_t  Manual;             // 0 = auto scan, 1 = manual row hold
extern uint8_t  HeldRow;            // manual mode: 1..8, 0 = all rows off

extern uint8_t  LevelOn, LevelOff, LevelMax;   // cell filter (F command)

extern uint8_t  Grid[8];            // filtered: bit c = sensor (r,c) sees something
extern uint8_t  Ambient;            // columns LOW with every row off
extern uint8_t  RawOn[8], RawOff[8];// last raw readings per row (X command)

void Scan_Step(void);               // call often from the main loop
void Scan_Restart(void);

#endif
