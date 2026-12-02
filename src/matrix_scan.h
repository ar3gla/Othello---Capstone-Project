// Author: Alfredo Regla
// Course: CECS 490A/B - Senior Capstone Design
// Project: Reversi-ously Smart (Othello+)
// File: matrix_scan.h - IR sensor matrix scanning driver (8x8, MOSFET row switching)

#ifndef MATRIX_SCAN_H
#define MATRIX_SCAN_H

#include <stdint.h>

void MatrixScan_Init(void);
void MatrixScan_ReadAll(uint8_t board[8][8]);

#endif
