// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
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
// Configures the system clock to run from the PLL at 80 MHz using the
// LaunchPad's 16 MHz crystal. The 400 MHz PLL output is divided by 5
// (SYSDIV2 = 4) to give 80 MHz.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "PLL.h"

#define SYSDIV2_80MHZ  4     // 400 MHz / (4 + 1) = 80 MHz

void PLL_Init(void){
  SYSCTL_RCC2_R |= 0x80000000;                  // 0) use RCC2 for the advanced fields
  SYSCTL_RCC2_R |= 0x00000800;                  // 1) bypass the PLL while configuring
  SYSCTL_RCC_R = (SYSCTL_RCC_R & ~0x000007C0)   // 2) clear the XTAL field
               + 0x00000540;                    //    16 MHz crystal
  SYSCTL_RCC2_R &= ~0x00000070;                 //    main oscillator as the source
  SYSCTL_RCC2_R &= ~0x00002000;                 // 3) power up the PLL
  SYSCTL_RCC2_R |= 0x40000000;                  // 4) use the 400 MHz PLL output
  SYSCTL_RCC2_R = (SYSCTL_RCC2_R & ~0x1FC00000) //    clear the system divider
                + (SYSDIV2_80MHZ << 22);        //    80 MHz
  while((SYSCTL_RIS_R & 0x00000040) == 0){}     // 5) wait for the PLL to lock
  SYSCTL_RCC2_R &= ~0x00000800;                 // 6) stop bypassing the PLL
}
