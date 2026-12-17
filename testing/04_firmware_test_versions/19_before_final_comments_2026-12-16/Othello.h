// TEST CODE: version 19 (Dec 16): last working version before I cleaned up the comments (off-on-off reading).
// This file: Othello game functions.

// File name: Othello.h
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Public interface for the Othello game: human (black, moves first) against a
// Minimax AI with alpha-beta pruning (white). The game reads which cells hold
// a piece and says what color every cell's LED should show.

#ifndef OTHELLO_H
#define OTHELLO_H

#include <stdint.h>

#define AI_DEPTH  4                        // Minimax search depth: 4 = under ~1 s per move; 5-6 = stronger but can take seconds

// Start a new game: empty board plus the four center pieces.
void Othello_Init(void);

// Advance the game one step.
//   present[i] = 1 when cell i (row * 8 + col) holds a piece (hand-filtered)
//   confirm    = 1 when SW1 is pressed (accepts the AI's move without a piece,
//                for a cell whose sensor does not detect)
//   tick       = loop counter, used for blinking
void Othello_Step(const uint8_t present[64], int confirm, uint32_t tick);

// Color each cell's LED should show right now.
void Othello_Color(int cell, uint8_t *r, uint8_t *g, uint8_t *b);

#endif
