// TEST CODE: my first LED + IR sensor test, started on a 2x2 grid and grown to 4x4. Covering a sensor turns its LED off.
// This file: WS2812B LED driver.

// File name: WS2812.c
// Course number: CECS 490B
// Term: Spring 2026
// Project number: Othello
// Project description: 2x4 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Adrian Gustilo, Alfredo Regla, Gerald Calero, Paris Talebi
//
// Description:
// This file drives a chain of WS2812B addressable LEDs from SSI0 on PA5.
// The WS2812B protocol encodes each data bit as a pulse whose width selects
// a zero or a one, so the serial port runs at 3.333 MHz and every LED bit is
// sent as four SPI bits. A one becomes 1110 and a zero becomes 1000. Colors
// are staged in a frame buffer in green, red, blue order and the whole buffer
// is shifted out at once, followed by a low period that latches the frame.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "WS2812.h"


// Frame buffer, one row per LED, stored in the GRB order the parts expect.
static uint8_t LEDBuffer[NUM_LEDS][3];


// SSI0 transmit on PA5.
// SSIClk = 80MHz / (2 * (1 + 11)) = 3.333 MHz, 300 ns per SPI bit.
void WS2812_Init(void){
  volatile unsigned long delay;
  SYSCTL_RCGCSSI_R  |= 0x01;           // activate SSI0
  SYSCTL_RCGCGPIO_R |= 0x01;           // activate port A
  delay = SYSCTL_RCGCGPIO_R;
  delay = SYSCTL_RCGCGPIO_R;

  GPIO_PORTA_AFSEL_R |= 0x20;          // alt funct on PA5
  GPIO_PORTA_PCTL_R  &= ~0x00F00000;
  GPIO_PORTA_PCTL_R  |= 0x00200000;    // PA5 as SSI0Tx
  GPIO_PORTA_AMSEL_R &= ~0x20;
  GPIO_PORTA_DEN_R   |= 0x20;
  GPIO_PORTA_DR8R_R  |= 0x20;          // 8 mA drive

  SSI0_CR1_R  = 0x00000000;            // disable SSI, master mode
  SSI0_CC_R   = 0x00000000;            // system clock
  SSI0_CPSR_R = 2;                     // prescale divider
  SSI0_CR0_R  = 0x00000B07;            // SCR=11, SPH=0, SPO=0, 8-bit
  SSI0_CR1_R |= 0x00000002;            // enable SSI
}


// Send one WS2812B byte as four SPI frames: '0' -> 1000, '1' -> 1110
static void WS2812_SendByte(uint8_t b){
  uint8_t hi, lo;
  int i;
  for(i = 0; i < 4; i++){
    hi = (b & 0x80) ? 0xE0 : 0x80;
    lo = (b & 0x40) ? 0x0E : 0x08;
    while((SSI0_SR_R & 0x02) == 0){};  // wait for room in TX FIFO
    SSI0_DR_R = hi | lo;
    b <<= 2;
  }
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


// Shift the whole frame buffer out, then hold low display 
void WS2812_Show(void){
  volatile unsigned long wait;
  int i, c;
  for(i = 0; i < NUM_LEDS; i++){
    for(c = 0; c < 3; c++){
      WS2812_SendByte(LEDBuffer[i][c]);
    }
  }
  while(SSI0_SR_R & 0x10){};           // wait for BSY to clear
  wait = 2500;                         // latch
  while(wait) wait--;
}