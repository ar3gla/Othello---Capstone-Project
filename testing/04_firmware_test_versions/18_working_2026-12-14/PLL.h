// TEST CODE: version 18 (Dec 14): working version on Dec 14 with noise thresholds, pulsed emitters and drift tracking.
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
// that raises the system clock to 80 MHz and the delay whose timing depends
// on that clock rate. The cycle counter is exposed so the LED driver can time
// its bits directly.

#ifndef PLL_H
#define PLL_H

#include <stdint.h>

#define CPU_HZ        80000000UL
#define CYCLES_PER_US (CPU_HZ / 1000000UL)              // 80 cycles = 1 us
#define DWT_CYCCNT_R  (*((volatile uint32_t *)0xE0001004))

void PLL_Init(void);
void Delay_us(uint32_t us);

#endif
