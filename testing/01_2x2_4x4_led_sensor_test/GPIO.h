// TEST CODE: my first LED + IR sensor test, started on a 2x2 grid and grown to 4x4. Covering a sensor turns its LED off.
// This file: sensor matrix settings and functions.

// File name: GPIO.h
// Course number: CECS 490B
// Term: Spring 2026
// Project number: Othello
// Project description: 4x4 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Public interface for the sensor matrix module. Declares the matrix
// dimensions, the port initialization routines, the scan routine, and the
// detection state array that the scan fills in.

#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>

#define NUM_ROWS     4                     // MOSFET driven emitter rows
#define NUM_COLS     4                     // phototransistor column lines
#define NUM_SENSORS  (NUM_ROWS * NUM_COLS)
#define COL_MASK     0x0F                  // PE0-PE3 are the column lines

// Detection results from the most recent scan.
// Index = row * NUM_COLS + col. A value of 1 means that cell detected.
extern uint8_t SensorState[NUM_SENSORS];

void PortE_Init(void);
void PortB_Init(void);
void Matrix_Scan(void);

#endif