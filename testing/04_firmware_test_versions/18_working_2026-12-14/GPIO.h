// TEST CODE: version 18 (Dec 14): working version on Dec 14 with noise thresholds, pulsed emitters and drift tracking.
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

// Multi-pulse reading: each row's emitters blink PULSES times and the on-minus-off
// differences are averaged, so lamp flicker cancels. 1 = the old single reading.
#define PULSES        4
#define PULSE_ON_US   1000                  // emitters on -> read
#define PULSE_OFF_US  1000                  // emitters off -> read

// Sensing mode
//   1 = per-cell change: at power-up, with the board EMPTY, every cell's normal
//       signal (rows-off voltage minus row-on voltage, the same "signal" the
//       v14 tester shows) is recorded. A cell then turns on only when its
//       signal rises enough above its own empty value (see below).
//       (only safe with the column pull-ups on 3.3V)
//   0 = original digital read (chip's fixed ~1.15V LOW level)
#define USE_ADC      1

// Thresholds. Every cell's empty value is measured at each reset, then:
//   USE_RISE_TABLE 0 (no cover): the same rise for every cell
//     turns ON  when its signal rises more than ON_RISE_MV  above its empty value
//     turns OFF when the rise falls below OFF_RISE_MV
//     (measured 2026-12-14 without the cover: pieces rise 560-910 mV, never
//      below ~330; empty noise ~50 mV, ~170 mV on row 1)
//   USE_RISE_TABLE 1 (wood cover): each cell's own threshold from the rise it
//     showed with a piece (PieceRiseMV table in GPIO.c), ON_PERCENT / OFF_PERCENT of it
//   USE_NOISE_THRESHOLD 1 (default, overrides the two above): at every reset each
//     cell's noise (standard deviation of its CAL_SCANS empty readings) is
//     measured, and it turns ON at NOISE_MULT x its noise above its empty value
//     (kept between NOISE_MIN_ON_MV and NOISE_MAX_ON_MV), OFF below
//     NOISE_OFF_PERCENT of that. Nothing to measure by hand: it adapts to the room.
#define USE_NOISE_THRESHOLD 1
#define AVG_SCANS           4             // each cell's signal = average of its last 4 scans (~0.13 s)
#define AVG_NOISE_DIV10     20            // 10 x sqrt(AVG_SCANS): how much the averaging divides the noise
#define NOISE_MULT          5
#define NOISE_MIN_ON_MV     150           // never more sensitive than this
#define ROW1_MIN_ON_MV      150           // row 1 (scanned first) jumps more than the others
#define NOISE_MAX_ON_MV     500           // cap, in case something moved during the blue flash
#define NOISE_OFF_PERCENT   60
#define USE_RISE_TABLE  1
#define ON_RISE_MV      300               // higher = needs a bigger change (less sensitive)
#define OFF_RISE_MV     180               // keep below ON_RISE_MV so cells don't flicker

// Drift tracking: while a cell has no piece, its empty value slowly follows its
// signal, so gradual light changes during a game are absorbed. It only follows
// rises smaller than DRIFT_BAND_MV (a piece or hand rises more and is not
// followed); drops of any size are followed.
#define USE_DRIFT       1                 // 1 = drift tracking on
#define DRIFT_STEP_MV   1                 // most the empty value moves per scan (~30 mV/s)
#define DRIFT_BAND_MV   40                // keep well below any piece's rise, or a weak piece gets absorbed

#define ON_PERCENT      50                // (table mode) higher = needs a bigger change
#define OFF_PERCENT     30                // keep below ON_PERCENT so cells don't flicker
#define MIN_RISE_MV     150               // smallest ON threshold: above the ~100 mV scan-to-scan swing
#define UNKNOWN_RISE_MV 800               // used for cells not measured yet (gives a 400 mV threshold)
#define CAL_SCANS      32                 // scans averaged for each cell's empty value (~1 s)
#define ADC_AVG        4                  // hardware averaging: 0 = none, 1 = 2x, 2 = 4x,
                                          // 3 = 8x ... 6 = 64x (more = less noise, slower)

// Debug values (USE_ADC = 1). Add them to a Watch window in the Keil debugger.
extern int16_t CellDropMV[NUM_SENSORS];   // each cell's signal on the last scan, in mV
extern int16_t CellEmptyMV[NUM_SENSORS];  // each cell's empty value from power-up, in mV
extern int16_t CellChangeMV[NUM_SENSORS]; // signal minus empty value: what is compared to the threshold
extern int16_t CellNoiseMV[NUM_SENSORS];  // each cell's empty-board noise (std dev) from power-up, in mV
extern int16_t CellOnRiseMV[NUM_SENSORS]; // each cell's own ON threshold (rise needed), in mV

// Slow detection: a second, much smoother average of each cell (about 0.5 s),
// so a weak piece (rise ~50 mV, lost in the fast reading's noise) still stands
// out. The game only uses it on cells where it is waiting for a piece.
#define USE_SLOW_DETECT 1
#define SLOW_SHIFT      4                 // average weight 1/16 per scan (~0.5 s); 5 = smoother, slower
#define SLOW_MULT       4                 // slow threshold = this x the slow average's noise
#define SLOW_MIN_ON_MV  100               // never more sensitive than this
#define SLOW_MAX_ON_MV  150               // never less sensitive than the fast threshold
extern int16_t CellSlowMV[NUM_SENSORS];   // slow-average rise above the empty value, in mV
extern int16_t CellSlowOnMV[NUM_SENSORS]; // slow rise needed to turn on, in mV
extern uint8_t SlowState[NUM_SENSORS];    // 1 = the slow average sees a piece

// Record every cell's empty value. The board must be empty and hands away.
// Called once at power-up (does nothing when USE_ADC = 0).
void Matrix_Calibrate(void);

// Detection results from the most recent scan.
// Index = row * NUM_COLS + col. A value of 1 means that cell detected.
extern uint8_t SensorState[NUM_SENSORS];

void Matrix_Init(void);
void Matrix_Scan(void);

#endif
