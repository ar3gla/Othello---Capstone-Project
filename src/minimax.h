// Author: Alfredo Regla
// Course: CECS 490A/B - Senior Capstone Design
// Project: Reversi-ously Smart (Othello+)
// File: minimax.h - Minimax AI with Alpha-Beta Pruning (depth-6)

#ifndef MINIMAX_H
#define MINIMAX_H

#include <stdint.h>
#include "game_logic.h"

#define AI_SEARCH_DEPTH 6

void Minimax_GetBestMove(uint8_t board[BOARD_SIZE][BOARD_SIZE], uint8_t ai_player,
                         uint8_t *best_row, uint8_t *best_col);

int  Minimax_EvalBoard(uint8_t board[BOARD_SIZE][BOARD_SIZE], uint8_t ai_player);

#endif
