// TEST CODE: my first LED + IR sensor test, started on a 2x2 grid and grown to 4x4. Covering a sensor turns its LED off.
// This file: clock functions.

// File name: PLL.h
// Course number: CECS 490B
// Term: Spring 2026
// Project number: Othello
// Project description: 4x4 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Public interface for the phase locked loop module. Declares the routine
// that raises the system clock to 80 MHz and the busy wait delay whose
// timing depends on that clock rate.

#ifndef PLL_H
#define PLL_H

#include <stdint.h>

void PLL_Init(void);
void Delay_us(uint32_t us);

#endif