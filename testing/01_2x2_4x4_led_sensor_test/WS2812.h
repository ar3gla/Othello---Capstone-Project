// TEST CODE: my first LED + IR sensor test, started on a 2x2 grid and grown to 4x4. Covering a sensor turns its LED off.
// This file: LED driver functions.

// File name: WS2812.h
// Course number: CECS 490B
// Term: Spring 2026
// Project number: Othello
// Project description: 2x4 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: ALfredo Regla
//
// Description:
// Public interface for the addressable LED module. Declares the length of the
// LED chain and the routines used to stage colors in the frame buffer and
// transmit that buffer to the strip.

#ifndef WS2812_H
#define WS2812_H

#include <stdint.h>

#define NUM_LEDS     22       // number of WS2812B devices in the chain

void WS2812_Init(void);
void WS2812_SetColor(int n, uint8_t red, uint8_t green, uint8_t blue);
void WS2812_AllOff(void);
void WS2812_Show(void);

#endif