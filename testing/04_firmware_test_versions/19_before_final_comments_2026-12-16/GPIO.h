// TEST CODE: version 19 (Dec 16): last working version before I cleaned up the comments (off-on-off reading).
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

// 1 = off-on-off reading: each row's on reading is compared with the average of
//     the off readings just before and after it (cancels lamp flicker), same speed.
// 0 = the original single off-then-on reading.
#define OFF_ON_OFF   1

// Sensing mode
//   1 = per-cell change: at power-up, with the board EMPTY, every cell's normal
//       signal (rows-off voltage minus row-on voltage, the same "signal" the
//       v14 tester shows) is recorded. A cell then turns on only when its
//       signal rises enough above its own empty value (see below).
//       (only safe with the column pull-ups on 3.3V)
//   0 = original digital read (chip's fixed ~1.15V LOW level)
#define USE_ADC      1

// Each cell gets its own threshold from the rise it actually showed with a
// piece on it (PieceRiseMV table in GPIO.c, measured over the serial port):
//   turns ON  when it rises more than ON_PERCENT  of its measured rise
//   turns OFF when the rise falls below OFF_PERCENT of its measured rise
#define ON_PERCENT      50                // higher = needs a bigger change (less sensitive)
#define OFF_PERCENT     30                // keep below ON_PERCENT so cells don't flicker
#define MIN_RISE_MV     100               // smallest ON threshold: above the ~70 mV empty swing (r8c5 rises only ~120 mV)
#define UNKNOWN_RISE_MV 800               // used for cells not measured yet (gives a 400 mV threshold)
#define CAL_SCANS      16                 // scans averaged for each cell's empty value
#define ADC_AVG        4                  // hardware averaging: 0 = none, 1 = 2x, 2 = 4x,
                                          // 3 = 8x ... 6 = 64x (more = less noise, slower)

// Debug values (USE_ADC = 1). Add them to a Watch window in the Keil debugger.
extern int16_t CellDropMV[NUM_SENSORS];   // each cell's signal on the last scan, in mV
extern int16_t CellEmptyMV[NUM_SENSORS];  // each cell's empty value from power-up, in mV
extern int16_t CellChangeMV[NUM_SENSORS]; // signal minus empty value: what is compared to the threshold
extern int16_t CellOnRiseMV[NUM_SENSORS]; // each cell's own ON threshold (rise needed), in mV

// Record every cell's empty value. The board must be empty and hands away.
// Called once at power-up (does nothing when USE_ADC = 0).
void Matrix_Calibrate(void);

// Detection results from the most recent scan.
// Index = row * NUM_COLS + col. A value of 1 means that cell detected.
extern uint8_t SensorState[NUM_SENSORS];

void Matrix_Init(void);
void Matrix_Scan(void);

#endif
