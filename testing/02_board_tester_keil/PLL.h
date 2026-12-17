// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: clock functions.

// File name: PLL.h
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Public interface for the phase locked loop module. Declares the routine
// that raises the system clock to 80 MHz. Every timing value in the other
// modules (UART baud rate, scan times, LED bit times) assumes this clock.

#ifndef PLL_H
#define PLL_H

#include <stdint.h>

void PLL_Init(void);

#endif
