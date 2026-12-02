// Author: Alfredo Regla
// Course: CECS 490A/B - Senior Capstone Design
// Project: Reversi-ously Smart (Othello+)
// File: minimax.c - Minimax AI with Alpha-Beta Pruning
//
// Board evaluation:
//   score = positional_weight[row][col] + 2 * (ai_moves - human_moves)
//
// Positional weights:
//   Corners (+4): never flippable — highest strategic value
//   X-squares (-4): diagonal to corners — gifts corner to opponent
//   Edges (+2): stable after corner is captured
//   C-squares (-3): adjacent to corners along edges
//   Interior (0-1): general interior squares

#include "minimax.h"
#include "game_logic.h"

static const int8_t POSITION_WEIGHTS[BOARD_SIZE][BOARD_SIZE] = {
    { 4, -3,  2,  1,  1,  2, -3,  4},
    {-3, -4, -1, -1, -1, -1, -4, -3},
    { 2, -1,  1,  0,  0,  1, -1,  2},
    { 1, -1,  0,  1,  1,  0, -1,  1},
    { 1, -1,  0,  1,  1,  0, -1,  1},
    { 2, -1,  1,  0,  0,  1, -1,  2},
    {-3, -4, -1, -1, -1, -1, -4, -3},
    { 4, -3,  2,  1,  1,  2, -3,  4}
};

// Source code to be added
