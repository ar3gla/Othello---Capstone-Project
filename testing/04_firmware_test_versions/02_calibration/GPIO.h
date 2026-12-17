// TEST CODE: version 2 (Dec 6): first calibration try: board reads itself empty at reset, a cell counts at 85% of its change.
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
// dimensions, the scan settings, the port initialization, calibration and
// scan routines, and the detection state array that the scan fills in.
//
// Pins:
//   Rows (MOSFET gates):  r1 PB0, r2 PB1, r3 PB2, r4 PB3, r5 PB4, r6 PB5, r7 PE2, r8 PE3
//   Columns (inputs):     c1 PD0, c2 PD1, c3 PD2, c4 PD3, c5 PD6, c6 PD7, c7 PF0, c8 PE1
//                         (external 100k pull-up to 3.3V on each, plus the
//                          chip's internal pull-up of about 20k)
//   SW1 (PF4):            press to calibrate again (board must be empty)
//   PB6/PB7 are not used: on the LaunchPad they are tied to PD0/PD1 (R9/R10).

#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>

#define NUM_ROWS     8                     // MOSFET driven emitter rows
#define NUM_COLS     8                     // phototransistor column lines
#define NUM_SENSORS  (NUM_ROWS * NUM_COLS)

// Scan settings
#define GAP_US          100     // all rows off before each row
#define SCAN_MAX_US     600     // longest a row stays on while its columns are timed
#define DETECT_PERCENT  85      // a cell is a piece when its column falls in less than
                                // this % of the time it took with the board empty.
                                // Lower = needs a stronger reflection (less sensitive).
                                // Higher = detects weaker pieces (more sensitive).
#define CAL_SCANS       16      // empty-board scans used to calibrate

// Detection results from the most recent scan.
// Index = row * NUM_COLS + col. A value of 1 means that cell detected.
extern uint8_t SensorState[NUM_SENSORS];

void Matrix_Init(void);
void Matrix_Calibrate(void);   // run with the board EMPTY
void Matrix_Scan(void);
int  SW1_Pressed(void);        // 1 while SW1 (PF4) is held down

#endif
