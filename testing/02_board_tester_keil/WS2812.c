// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: WS2812B LED driver.

// File name: WS2812.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Drives a chain of WS2812B LEDs by bit-banging PA2 (through a 74AHCT125
// level shifter). Each bit is 1.25 us long; a zero is high for 400 ns and a
// one is high for 800 ns. Timing comes from the DWT cycle counter at 80 MHz.
// Colors are stored in green, red, blue order and scaled by Brightness when
// sent. A low period of at least 300 us latches the frame. One frame of 64
// LEDs takes about 1.9 ms, and the sensor scan does not run during it.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "WS2812.h"
#include "Timer.h"

#define LED_DATA  (*((volatile uint32_t *)0x40004010))   // PA2 bit-specific

#define T0H   32      // 400 ns high for a 0
#define T1H   64      // 800 ns high for a 1
#define TBIT  100     // 1.25 us bit period

uint16_t NumLeds = 64;
uint8_t  Brightness = 40;

static uint8_t LEDBuffer[MAX_LEDS * 3];   // GRB, as set by the program
static uint8_t OutBuffer[MAX_LEDS * 3];   // GRB, scaled by Brightness

void WS2812_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x01;               // activate port A
  while((SYSCTL_PRGPIO_R & 0x01) == 0){}
  GPIO_PORTA_AMSEL_R &= ~0x04;
  GPIO_PORTA_PCTL_R  &= ~0x00000F00;
  GPIO_PORTA_AFSEL_R &= ~0x04;
  GPIO_PORTA_DIR_R   |= 0x04;              // PA2 output
  GPIO_PORTA_DR8R_R  |= 0x04;              // 8 mA drive
  GPIO_PORTA_DEN_R   |= 0x04;
  LED_DATA = 0;
}

void WS2812_SetColor(uint32_t n, uint8_t red, uint8_t green, uint8_t blue){
  if(n >= MAX_LEDS) return;
  LEDBuffer[n * 3]     = green;
  LEDBuffer[n * 3 + 1] = red;
  LEDBuffer[n * 3 + 2] = blue;
}

void WS2812_Fill(uint8_t red, uint8_t green, uint8_t blue){
  uint32_t i;
  for(i = 0; i < NumLeds; i++) WS2812_SetColor(i, red, green, blue);
}

void WS2812_Show(void){
  uint32_t i, n = (uint32_t)NumLeds * 3, start;
  for(i = 0; i < n; i++) OutBuffer[i] = (uint8_t)(((uint32_t)LEDBuffer[i] * Brightness + 127) / 255);
  start = DWT_CYCCNT_R;
  for(i = 0; i < n; i++){
    uint8_t byte = OutBuffer[i], mask;
    for(mask = 0x80; mask; mask >>= 1){
      uint32_t th = (byte & mask) ? T1H : T0H;
      while((DWT_CYCCNT_R - start) < TBIT){}   // wait for the start of the next bit
      start = DWT_CYCCNT_R;
      LED_DATA = 0x04;
      while((DWT_CYCCNT_R - start) < th){}
      LED_DATA = 0;
    }
  }
  Delay_us(300);                                // latch
}

void WS2812_Test(void){
  uint32_t i;
  WS2812_Fill(255, 0, 0); WS2812_Show(); Delay_ms(600);
  WS2812_Fill(0, 255, 0); WS2812_Show(); Delay_ms(600);
  WS2812_Fill(0, 0, 255); WS2812_Show(); Delay_ms(600);
  for(i = 0; i < NumLeds; i++){
    WS2812_Fill(0, 0, 0);
    WS2812_SetColor(i, 255, 120, 0);
    WS2812_Show();
    Delay_ms(250);
  }
  WS2812_Fill(0, 0, 0); WS2812_Show();
}
