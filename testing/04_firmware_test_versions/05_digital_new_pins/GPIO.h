// TEST CODE: version 5 (Dec 9): digital reading on the new column pins.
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

#define SETTLE_US    1000                // row on -> read columns
#define GAP_US       500                  // all rows off before each row

// Detection results from the most recent scan.
// Index = row * NUM_COLS + col. A value of 1 means that cell detected.
extern uint8_t SensorState[NUM_SENSORS];

void Matrix_Init(void);
void Matrix_Scan(void);

#endif
