// TEST CODE: version 12 (Dec 10): faster scan with self-calibration and slow drift tracking.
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

#define SETTLE_US    1000                 // row on -> read columns
#define GAP_US       500                  // all rows off before each row
                                          // one full scan = 8 x (GAP_US + SETTLE_US) = 12 ms
                                          // changing either one needs a new piece calibration (SW1)

// Sensing mode
//   1 = per-cell change: at power-up, with the board EMPTY, every cell's normal
//       signal (rows-off voltage minus row-on voltage, the same "signal" the
//       v14 tester shows) is recorded. A cell then turns on only when its
//       signal rises enough above its own empty value (see below).
//       (only safe with the column pull-ups on 3.3V)
//   0 = original digital read (chip's fixed ~1.15V LOW level)
#define USE_ADC      1

// Each cell gets its own threshold from the rise it actually showed with a
// piece on it (PieceRiseMV, measured by the board itself, see SW1 below):
//   turns ON  when it rises more than ON_PERCENT  of its measured rise
//   turns OFF when the rise falls below OFF_PERCENT of its measured rise
//
// Calibration, no PC needed:
//   Empty values: recorded automatically at every power-up or reset (LEDs
//     blue, board must be empty), then slowly follow lighting changes on
//     their own while a cell is empty (DRIFT_SHIFT).
//   Piece values: put pieces on the cells and press SW1 (LEDs green). Each
//     cell that rose at least PIECE_MIN_MV gets its new value; cells without
//     a piece keep their old one. Saved in the chip's EEPROM, so it survives
//     power-off. Only needed again after changing the hardware, the wood or
//     SETTLE_US / GAP_US (a saved table from other timing is ignored).
#define ON_PERCENT      50                // higher = needs a bigger change (less sensitive)
#define OFF_PERCENT     30                // keep below ON_PERCENT so cells don't flicker
#define MIN_RISE_MV     150               // smallest ON threshold: above the ~100 mV scan-to-scan swing
#define UNKNOWN_RISE_MV 800               // used for cells not measured yet (gives a 400 mV threshold)
#define PIECE_MIN_MV    120               // piece calibration ignores cells that rose less (no piece)
#define DRIFT_SHIFT     6                 // empty values follow slow changes: 1/64 of the difference
                                          // per scan while a cell is empty (0 = off)
#define CAL_SCANS      16                 // scans averaged for each cell's empty value
#define ADC_AVG        4                  // hardware averaging: 0 = none, 1 = 2x, 2 = 4x,
                                          // 3 = 8x ... 6 = 64x (more = less noise, slower)

// Debug values (USE_ADC = 1). Add them to a Watch window in the Keil debugger.
extern int16_t CellDropMV[NUM_SENSORS];   // each cell's signal on the last scan, in mV
extern int16_t CellEmptyMV[NUM_SENSORS];  // each cell's empty value from power-up, in mV
extern int16_t CellChangeMV[NUM_SENSORS]; // signal minus empty value: what is compared to the threshold
extern int16_t CellOnRiseMV[NUM_SENSORS]; // each cell's own ON threshold (rise needed), in mV
extern int16_t PieceRiseMV[NUM_SENSORS];  // each cell's measured rise with a piece, in mV (0 = not measured)

// Record every cell's empty value. The board must be empty and hands away.
// Called once at power-up (does nothing when USE_ADC = 0).
void Matrix_Calibrate(void);

// Record each cell's rise with a piece on it and save it to EEPROM.
// Put pieces on the cells first. Returns how many cells were updated.
int Matrix_CalibratePieces(void);

// Detection results from the most recent scan.
// Index = row * NUM_COLS + col. A value of 1 means that cell detected.
extern uint8_t SensorState[NUM_SENSORS];

void Matrix_Init(void);
void Matrix_Scan(void);

#endif
