// TEST CODE: version 18 (Dec 14): working version on Dec 14 with noise thresholds, pulsed emitters and drift tracking.
// This file: Othello rules on bitboards.

// File name: othello_rules.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Paris Talebi, Alfredo Regla, Gerald Calero, Hector TODO-last-name
//
// Description:
// Othello rules on bitboards (see othello_rules.h). Legal moves for all 64
// cells are found at once with shifts: from every disc of `me`, walk over
// runs of opponent discs in each of the 8 directions, and an empty cell at
// the end of a run is a legal move. This replaces scanning each cell one by
// one, which was where the Python version spent about 92% of its time.

#include "othello_rules.h"

// Masks that stop a shift from wrapping around the left or right edge.
#define NOT_A  0xFEFEFEFEFEFEFEFEULL       // every cell except column 1
#define NOT_H  0x7F7F7F7F7F7F7F7FULL       // every cell except column 8

// Shift every disc one cell in direction d.
//   d: 0 = right, 1 = left, 2 = down, 3 = up,
//      4 = down-right, 5 = down-left, 6 = up-right, 7 = up-left
static bb_t Shift(bb_t b, int d){
  switch(d){
    case 0:  return (b << 1) & NOT_A;
    case 1:  return (b >> 1) & NOT_H;
    case 2:  return  b << 8;
    case 3:  return  b >> 8;
    case 4:  return (b << 9) & NOT_A;
    case 5:  return (b << 7) & NOT_H;
    case 6:  return (b >> 7) & NOT_A;
    default: return (b >> 9) & NOT_H;
  }
}

// One direction of Rules_Moves, written out so the compiler can use constant
// shifts (much faster on the 32-bit Cortex-M4 than a shift chosen at run time).
#define MOVES_DIR(SH, AMT, MASK)                                        \
  {                                                                     \
    bb_t o = opp & (MASK);                                              \
    bb_t run = o & (me SH AMT);                                         \
    run |= o & (run SH AMT); run |= o & (run SH AMT);                   \
    run |= o & (run SH AMT); run |= o & (run SH AMT);                   \
    run |= o & (run SH AMT);                                            \
    moves |= empty & (MASK) & (run SH AMT);                             \
  }

bb_t Rules_Moves(bb_t me, bb_t opp){
  bb_t empty = ~(me | opp), moves = 0;
  MOVES_DIR(<<, 1, NOT_A)                  // right
  MOVES_DIR(>>, 1, NOT_H)                  // left
  MOVES_DIR(<<, 8, ~(bb_t)0)               // down
  MOVES_DIR(>>, 8, ~(bb_t)0)               // up
  MOVES_DIR(<<, 9, NOT_A)                  // down-right
  MOVES_DIR(<<, 7, NOT_H)                  // down-left
  MOVES_DIR(>>, 7, NOT_A)                  // up-right
  MOVES_DIR(>>, 9, NOT_H)                  // up-left
  return moves;
}

bb_t Rules_Flips(bb_t me, bb_t opp, int cell){
  bb_t start = BIT(cell), flips = 0;
  int d;
  if((me | opp) & start) return 0;         // cell is not empty
  for(d = 0; d < 8; d++){
    bb_t line = 0, b = Shift(start, d);
    while(b & opp){ line |= b; b = Shift(b, d); }
    if(b & me) flips |= line;              // run ends on my disc: those discs flip
  }
  return flips;
}

int Rules_Count(bb_t b){
  uint32_t lo = (uint32_t)b, hi = (uint32_t)(b >> 32);
  lo = lo - ((lo >> 1) & 0x55555555u);
  hi = hi - ((hi >> 1) & 0x55555555u);
  lo = (lo & 0x33333333u) + ((lo >> 2) & 0x33333333u);
  hi = (hi & 0x33333333u) + ((hi >> 2) & 0x33333333u);
  lo = (lo + (lo >> 4)) & 0x0F0F0F0Fu;
  hi = (hi + (hi >> 4)) & 0x0F0F0F0Fu;
  return (int)(((lo + hi) * 0x01010101u) >> 24);
}

int Rules_First(bb_t b){
  int n = 0;
  if(b == 0) return -1;
  if((uint32_t)b == 0){ b >>= 32; n = 32; }
  while((b & 1) == 0){ b >>= 1; n++; }
  return n;
}
