// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: LED driver functions.

// File name: WS2812.h
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Public interface for the addressable LED module. Declares the size of the
// LED chain, the active LED count and brightness, and the routines used to
// stage colors in the frame buffer and send that buffer to the strip.

#ifndef WS2812_H
#define WS2812_H

#include <stdint.h>

#define MAX_LEDS  64          // WS2812B devices on the board

extern uint16_t NumLeds;      // LEDs actually sent, 1..MAX_LEDS
extern uint8_t  Brightness;   // 0..255, scales every color when sent

void WS2812_Init(void);
void WS2812_SetColor(uint32_t n, uint8_t red, uint8_t green, uint8_t blue);
void WS2812_Fill(uint8_t red, uint8_t green, uint8_t blue);
void WS2812_Show(void);
void WS2812_Test(void);       // red, green, blue, then a chase down the strip

#endif
