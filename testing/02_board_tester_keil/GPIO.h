// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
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
// Public interface for the board pin module: the eight row outputs that
// drive the MOSFET gates, the eight column inputs from the phototransistors,
// the onboard LEDs and the SW1 button.
//
// Pins:
//   Rows (MOSFET gates):  r1 PB0, r2 PB1, r3 PB2, r4 PB3, r5 PB4, r6 PB5, r7 PE2, r8 PE3
//                         PB6/PB7 are not used: on the LaunchPad they are tied
//                         to PD0/PD1 through R9/R10.
//   Columns (inputs):     c1 PD0, c2 PD1, c3 PD2, c4 PD3, c5 PD6, c6 PD7, c7 PF0, c8 PE1
//                         (10k pull-up to 3.3V on each)
//   Onboard LEDs:         PF2 blue (command received), PF3 green (scanning)
//   SW1:                  PF4

#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>

// Bit-specific addresses (only the named pins are touched on a write)
#define BOARD_BLUE   (*((volatile uint32_t *)0x40025010))   // PF2
#define BOARD_GREEN  (*((volatile uint32_t *)0x40025020))   // PF3
#define SW1          (*((volatile uint32_t *)0x40025040))   // PF4, reads 0 when pressed

void    GPIO_Init(uint8_t rows);
void    Rows_SetCount(uint8_t rows);   // make the first 'rows' row pins outputs
void    Rows_Off(void);
void    Row_On(uint8_t r);             // r = 0..7, turns every other row off
uint8_t Columns_ReadLow(uint8_t cols); // bit c = 1 when column c is LOW

#endif
