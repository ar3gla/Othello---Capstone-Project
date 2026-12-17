// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: timer functions.

// File name: Timer.h
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Public interface for the timing module. It uses the Cortex-M4 DWT cycle
// counter, which counts one per CPU clock (12.5 ns at 80 MHz). The counter
// register is exposed directly so time-critical code (the WS2812B bit loop)
// can read it without a function call.

#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

#define CPU_HZ        80000000UL
#define US(x)         ((CPU_HZ / 1000000UL) * (x))   // microseconds to CPU cycles

#define DWT_CYCCNT_R  (*((volatile uint32_t *)0xE0001004))

void Timer_Init(void);
void Delay_us(uint32_t us);
void Delay_ms(uint32_t ms);

#endif
