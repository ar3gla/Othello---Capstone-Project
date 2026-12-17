// TEST CODE: my first LED + IR sensor test, started on a 2x2 grid and grown to 4x4. Covering a sensor turns its LED off.
// This file: 80 MHz clock setup.

// File name: PLL.c
// Course number: CECS 490B
// Term: Spring 2026
// Project number: Othello
// Project description: 2x4 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// This file configures the phase locked loop so the microcontroller runs
// from the 16 MHz main oscillator raised to an 80 MHz system clock. The
// WS2812B serial timing and the sensor settling delays both depend on this
// clock rate. A software busy wait delay is also provided here because its
// loop count is calibrated to the same 80 MHz clock.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "PLL.h"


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
}


// busy wait 
void Delay_us(uint32_t us){
  volatile uint32_t i;
  while(us--){
    for(i = 0; i < 10; i++){}
  }
}