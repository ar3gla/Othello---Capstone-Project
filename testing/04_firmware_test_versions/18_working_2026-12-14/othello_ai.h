// TEST CODE: version 18 (Dec 14): working version on Dec 14 with noise thresholds, pulsed emitters and drift tracking.
// This file: AI functions.

// File name: othello_ai.h
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Paris Talebi, Alfredo Regla, Gerald Calero, Hector TODO-last-name
//
// Description:
// The AI opponent: Minimax with alpha-beta pruning, ported from Parnia's
// Python ai.py and extended with
//   - iterative deepening: search depth 1, then 2, 3 ... and keep the move
//     from the deepest search that finished
//   - a time limit per move, so the AI never takes longer than its level allows
//   - difficulty levels (search depth + time limit), chosen in AI_LEVELS below
//   - correct passing inside the search and real win/loss scoring at game end
//
// Difficulty (thinking time measured by running this code in a Cortex-M4
// emulator at 80 MHz; real board times may differ by about 30%)
//   Level  Name       Max depth  Time limit  Typical time on the board
//   1      Beginner   1          0.3 s       under 0.01 s (takes the best-looking square)
//   2      Easy       2          0.5 s       under 0.01 s
//   3      Medium     4          1.0 s       about 0.1 s
//   4      Hard       6          2.0 s       0.5 to 1.8 s
//   5      Expert     12         3.0 s       3 s: usually depth 6, deeper near the end of the game
// The time limit always wins: when it runs out, the AI plays the move from the
// deepest search it finished, so no level waits longer than its limit.
// The board's default level is GAME_AI_LEVEL in othello_game.h.

#ifndef OTHELLO_AI_H
#define OTHELLO_AI_H

#include <stdint.h>
#include "othello_rules.h"

#define AI_LEVEL_MIN  1
#define AI_LEVEL_MAX  5

typedef struct {
  const char *name;
  uint8_t  max_depth;                      // deepest search this level may finish
  uint16_t time_ms;                        // thinking time limit per move
} ai_level_t;

extern const ai_level_t AI_LEVELS[AI_LEVEL_MAX + 1];   // index 1..5 (0 unused)

typedef struct {
  int      cell;                           // chosen cell, -1 when the AI must pass
  int      depth;                          // deepest search that finished
  int32_t  score;                          // score of that search (positive = good for the AI)
  uint32_t nodes;                          // positions looked at
  uint32_t ms;                             // thinking time used
} ai_result_t;

// Pick the AI's move.
//   ai, human : the two sides' discs (see othello_rules.h)
//   level     : 1..5 (out-of-range values are clamped)
//   now_ms    : a millisecond clock (any start point; wrap-around is fine)
void Ai_Choose(bb_t ai, bb_t human, int level, uint32_t (*now_ms)(void), ai_result_t *out);

// Board score from the AI's side, used at the end of the search.
int32_t Ai_Evaluate(bb_t ai, bb_t human);

#ifdef AI_TUNING
// Test builds only: swap the weight table and mobility factor.
void Ai_SetEval(const int8_t weights[64], int mobility, int corner_aware);
#endif

#endif
