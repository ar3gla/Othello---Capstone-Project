// TEST CODE: version 18 (Dec 14): working version on Dec 14 with noise thresholds, pulsed emitters and drift tracking.
// This file: 80 MHz clock setup.

// File name: PLL.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// This file configures the phase locked loop so the microcontroller runs
// from the 16 MHz main oscillator raised to an 80 MHz system clock. It also
// starts the Cortex-M4 DWT cycle counter, which counts once per clock
// (12.5 ns). Delay_us uses that counter, so its delays are exact, and the
// WS2812B driver uses it to time each LED bit.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "PLL.h"

#define DEMCR_R     (*((volatile uint32_t *)0xE000EDFC))   // debug exception and monitor control
#define DWT_CTRL_R  (*((volatile uint32_t *)0xE0001000))   // DWT control


// 80mhz clk
void PLL_Init(void){
  SYSCTL_RCC2_R |= SYSCTL_RCC2_USERCC2;      // use RCC2 for extra fields
  SYSCTL_RCC2_R |= SYSCTL_RCC2_BYPASS2;      // bypass PLL while initializing
  SYSCTL_RCC_R  &= ~SYSCTL_RCC_XTAL_M;       // clear crystal field
  SYSCTL_RCC_R  += SYSCTL_RCC_XTAL_16MHZ;    // 16 MHz crystal
  SYSCTL_RCC2_R &= ~SYSCTL_RCC2_OSCSRC2_M;   // clear oscillator source field
  SYSCTL_RCC2_R += SYSCTL_RCC2_OSCSRC2_MO;   // main oscillator
  SYSCTL_RCC2_R &= ~SYSCTL_RCC2_PWRDN2;      // power up the PLL
  SYSCTL_RCC2_R |= SYSCTL_RCC2_DIV400;       // use 400 MHz divider path
  SYSCTL_RCC2_R = (SYSCTL_RCC2_R & ~0x1FC00000) + (4 << 22);   // 400/5 = 80 MHz
  while((SYSCTL_RIS_R & SYSCTL_RIS_PLLLRIS) == 0){};           // wait for lock
  SYSCTL_RCC2_R &= ~SYSCTL_RCC2_BYPASS2;     // switch over to the PLL

  DEMCR_R |= 0x01000000;                     // turn on the DWT block
  DWT_CYCCNT_R = 0;
  DWT_CTRL_R |= 1;                           // start the cycle counter
}


// busy wait using the cycle counter (still correct when the counter wraps)
void Delay_us(uint32_t us){
  uint32_t start = DWT_CYCCNT_R;
  while((DWT_CYCCNT_R - start) < us * CYCLES_PER_US){};
}
