// Author: Alfredo Regla
// Course: CECS 490A/B - Senior Capstone Design
// Project: Reversi-ously Smart (Othello+)
// File: ws2812b.h - WS2812B addressable RGB LED strip driver (single-wire, 64 LEDs)

#ifndef WS2812B_H
#define WS2812B_H

#include <stdint.h>

void WS2812B_Init(void);
void WS2812B_SetColor(uint8_t index, uint8_t r, uint8_t g, uint8_t b);
void WS2812B_Show(void);
void WS2812B_Clear(void);
void WS2812B_Blink(uint8_t index, uint8_t r, uint8_t g, uint8_t b);

#endif
