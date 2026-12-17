// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: timer for the scan.

// File name: Timer.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Starts the DWT cycle counter and provides busy-wait delays built on it.
// The delays measure elapsed cycles, so they stay correct when the counter
// wraps around.

#include <stdint.h>
#include "Timer.h"

#define DEMCR_R     (*((volatile uint32_t *)0xE000EDFC))   // debug exception and monitor control
#define DWT_CTRL_R  (*((volatile uint32_t *)0xE0001000))   // DWT control

void Timer_Init(void){
  DEMCR_R |= 0x01000000;      // TRCENA: turn on the DWT block
  DWT_CYCCNT_R = 0;
  DWT_CTRL_R |= 1;            // CYCCNTENA: start counting
}

void Delay_us(uint32_t us){
  uint32_t start = DWT_CYCCNT_R;
  while((DWT_CYCCNT_R - start) < US(us)){}
}

void Delay_ms(uint32_t ms){
  while(ms--) Delay_us(1000);
}
