// TEST CODE: version 18 (Dec 14): working version on Dec 14 with noise thresholds, pulsed emitters and drift tracking.
// This file: rules functions.

// File name: othello_rules.h
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Paris Talebi, Alfredo Regla, Gerald Calero, Hector TODO-last-name
//
// Description:
// Othello rules on bitboards. A board side is one 64-bit number: bit n is
// set when that side has a disc on cell n, where n = row * 8 + col
// (r1c1 = 0, r1c8 = 7, r8c8 = 63). This is the same cell numbering the
// sensor matrix uses (SensorState[] in GPIO.c).

#ifndef OTHELLO_RULES_H
#define OTHELLO_RULES_H

#include <stdint.h>

typedef uint64_t bb_t;

#define BIT(n)  ((bb_t)1 << (n))

// Every cell where `me` can play.
bb_t Rules_Moves(bb_t me, bb_t opp);

// The opponent discs a move at `cell` would flip (0 = illegal move).
bb_t Rules_Flips(bb_t me, bb_t opp, int cell);

// Number of set bits (discs or moves).
int  Rules_Count(bb_t b);

// Lowest set cell, or -1 when b is 0.
int  Rules_First(bb_t b);

#endif
