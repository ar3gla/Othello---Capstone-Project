// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: serial port to the PC.

// File name: UART.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Initializes UART0 on PA0 (RX) and PA1 (TX) and provides simple polled
// input and output routines for characters, strings, decimal numbers and
// two-digit hex bytes.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "UART.h"

// Baud divisor = 80 MHz / (16 * 115200) = 43.403
// IBRD = 43, FBRD = round(0.403 * 64) = 26
void UART0_Init(void){
  SYSCTL_RCGCUART_R |= 0x01;                  // activate UART0
  while((SYSCTL_PRUART_R & 0x01) == 0){}
  UART0_CTL_R &= ~0x01;                       // disable UART while configuring
  UART0_IBRD_R = 43;
  UART0_FBRD_R = 26;
  UART0_LCRH_R = 0x70;                        // 8 bit, no parity, 1 stop, FIFOs on
  UART0_CTL_R |= 0x301;                       // enable RX, TX and the UART
  GPIO_PORTA_AFSEL_R |= 0x03;                 // alt function on PA1-0
  GPIO_PORTA_PCTL_R = (GPIO_PORTA_PCTL_R & 0xFFFFFF00) + 0x11;  // PA1-0 as UART
  GPIO_PORTA_AMSEL_R &= ~0x03;
  GPIO_PORTA_DEN_R |= 0x03;
}

int UART0_InCharNonBlocking(char *c){
  if(UART0_FR_R & 0x10) return 0;             // RX FIFO empty
  *c = (char)(UART0_DR_R & 0xFF);
  return 1;
}

void UART0_OutChar(char c){
  while(UART0_FR_R & 0x20){}                  // wait while the TX FIFO is full
  UART0_DR_R = c;
}

void UART0_OutString(const char *s){
  while(*s) UART0_OutChar(*s++);
}

void UART0_OutDec(uint32_t n){
  char b[11];
  int i = 0;
  if(n == 0){ UART0_OutChar('0'); return; }
  while(n){ b[i++] = (char)('0' + n % 10); n /= 10; }
  while(i) UART0_OutChar(b[--i]);
}

void UART0_OutHex8(uint8_t v){
  const char *h = "0123456789ABCDEF";
  UART0_OutChar(h[v >> 4]);
  UART0_OutChar(h[v & 15]);
}
