// TEST CODE: version 7 (Dec 10): ADC with a 2200 mV drop threshold and slower 2000/2000 us timing.
// This file: sensor matrix settings and functions.

// File name: GPIO.h
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Public interface for the sensor matrix module. Declares the matrix
// dimensions, the port initialization routines, the scan routine, and the
// detection state array that the scan fills in.
//
// Pins:
//   Rows (MOSFET gates):  r1 PB0, r2 PB1, r3 PB2, r4 PB3, r5 PB4, r6 PB5, r7 PE2, r8 PE3
//   Columns (inputs):     c1 PD0, c2 PD1, c3 PD2, c4 PD3, c5 PE0, c6 PE4, c7 PE5, c8 PE1
//                         (10k pull-up on each)
//   PB6/PB7 are not used: on the LaunchPad they are tied to PD0/PD1 (R9/R10).

#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>

#define NUM_ROWS     8                     // MOSFET driven emitter rows
#define NUM_COLS     8                     // phototransistor column lines

#define NUM_SENSORS  (NUM_ROWS * NUM_COLS)

#define SETTLE_US    2000                 // row on -> read columns (same as the v14 tester)
#define GAP_US       2000                 // all rows off before each row (same as the v14 tester)

// Sensing mode
//   1 = voltage drop: a cell is on when its column voltage drops by more than
//       DROP_MV when its row turns on (rows-off voltage minus row-on voltage,
//       the same "signal" the v14 tester shows)
//       (only safe with the column pull-ups on 3.3V)
//   0 = original digital read (chip's fixed ~1.15V LOW level)
#define USE_ADC      1

#define DROP_MV      2200                 // drop needed to count as a piece, in mV
                                          // lower = more sensitive, higher = less sensitive
#define ADC_AVG      2                    // hardware averaging: 0 = none, 1 = 2x, 2 = 4x,
                                          // 3 = 8x ... 6 = 64x (more = less noise, slower)

// Voltage drop of every cell from the most recent scan, in mV (USE_ADC = 1).
// Add it to a Watch window in the Keil debugger to tune DROP_MV.
extern int16_t CellDropMV[NUM_SENSORS];

// Detection results from the most recent scan.
// Index = row * NUM_COLS + col. A value of 1 means that cell detected.
extern uint8_t SensorState[NUM_SENSORS];

void Matrix_Init(void);
void Matrix_Scan(void);

#endif
