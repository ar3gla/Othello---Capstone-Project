// Author: Alfredo Regla
// Course: CECS 490A/B - Senior Capstone Design
// Project: Reversi-ously Smart (Othello+)
// File: st7735r.h - ST7735R 1.8" TFT SPI LCD driver (128x160, RGB565)

#ifndef ST7735R_H
#define ST7735R_H

#include <stdint.h>

void ST7735R_Init(void);
void ST7735R_DrawScore(uint8_t p1_score, uint8_t p2_score);
void ST7735R_DrawTurn(uint8_t player);
void ST7735R_DrawGameOver(uint8_t winner);

#endif
