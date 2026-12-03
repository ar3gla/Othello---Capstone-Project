// File name: WS2812.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// This file drives a chain of WS2812B addressable LEDs from PA2, through a
// 74AHCT125 level shifter. PA2 has no SSI transmit function, so each bit is
// generated in software and timed with the DWT cycle counter at 80 MHz. Every
// bit lasts 1.25 us: a zero is high for 400 ns and a one is high for 800 ns.
// Colors are staged in a frame buffer in green, red, blue order and the whole
// buffer is sent at once, followed by a low period that latches the frame.
// One frame of 64 LEDs takes about 1.9 ms.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "PLL.h"
#include "WS2812.h"


#define LED_DATA  (*((volatile uint32_t *)0x40004010))   // PA2 bit-specific address

// Times in 12.5 ns CPU cycles. The loop adds about 3-6 cycles to every high
// pulse, so the values are set a little short. Newer WS2812B parts read a 0
// that is high for more than about 380 ns as a 1, which makes "off" LEDs
// glow faintly.
// The project must be built with optimization on (-O2): at -O0 the loop is
// too slow and uneven for these timings and the strip shows wrong colors.
#define T0H   24      // ~300 ns + loop overhead, high for a 0
#define T1H   56      // ~700 ns + loop overhead, high for a 1
#define TBIT  100     // 1.25 us bit period


// Frame buffer, one row per LED, stored in the GRB order the parts expect.
static uint8_t LEDBuffer[NUM_LEDS][3];


// PA2 as a plain digital output.
void WS2812_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x01;           // activate port A
  while((SYSCTL_PRGPIO_R & 0x01) == 0){};

  GPIO_PORTA_AMSEL_R &= ~0x04;         // disable analog on PA2
  GPIO_PORTA_PCTL_R  &= ~0x00000F00;   // regular GPIO function
  GPIO_PORTA_AFSEL_R &= ~0x04;         // no alternate function
  GPIO_PORTA_DIR_R   |=  0x04;         // output
  GPIO_PORTA_DR8R_R  |=  0x04;         // 8 mA drive
  GPIO_PORTA_DEN_R   |=  0x04;         // enable digital I/O
  LED_DATA = 0;                        // idle low
}


// Stage a color for one LED. Nothing is sent until WS2812_Show is called.
void WS2812_SetColor(int n, uint8_t red, uint8_t green, uint8_t blue){
  if(n < 0 || n >= NUM_LEDS) return;
  LEDBuffer[n][0] = green;             // WS2812B wants G, then R, then B
  LEDBuffer[n][1] = red;
  LEDBuffer[n][2] = blue;
}


// all LEDS off
void WS2812_AllOff(void){
  int i;
  for(i = 0; i < NUM_LEDS; i++){
    WS2812_SetColor(i, 0, 0, 0);
  }
}


// Send the whole frame buffer, most significant bit first, then hold low to latch.
void WS2812_Show(void){
  const uint8_t *p = &LEDBuffer[0][0];
  uint32_t i, start, th;
  uint8_t b, mask;

  start = DWT_CYCCNT_R;
  for(i = 0; i < NUM_LEDS * 3; i++){
    b = p[i];
    for(mask = 0x80; mask; mask >>= 1){
      th = (b & mask) ? T1H : T0H;
      while((DWT_CYCCNT_R - start) < TBIT){};   // wait for the start of the next bit
      start = DWT_CYCCNT_R;
      LED_DATA = 0x04;                          // high
      while((DWT_CYCCNT_R - start) < th){};
      LED_DATA = 0;                             // low for the rest of the bit
    }
  }
  Delay_us(300);                                // latch
}
