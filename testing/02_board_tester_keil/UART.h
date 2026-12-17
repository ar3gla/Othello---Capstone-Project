// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: serial functions.

// File name: UART.h
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Public interface for the serial module. UART0 on PA0/PA1 runs at 115200
// 8N1 and reaches the computer through the LaunchPad's debug USB port as the
// "Stellaris Virtual Serial Port".

#ifndef UART_H
#define UART_H

#include <stdint.h>

void UART0_Init(void);
int  UART0_InCharNonBlocking(char *c);   // 1 = a byte was read into *c, 0 = nothing waiting
void UART0_OutChar(char c);
void UART0_OutString(const char *s);
void UART0_OutDec(uint32_t n);
void UART0_OutHex8(uint8_t v);

#endif
