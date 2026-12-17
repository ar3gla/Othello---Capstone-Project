// TEST CODE: version 18 (Dec 14): working version on Dec 14 with noise thresholds, pulsed emitters and drift tracking.
// This file: game settings.

// File name: othello_game.h
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Paris Talebi, Alfredo Regla, Gerald Calero, Hector TODO-last-name
//
// Description:
// Game flow for the Othello board, the same flow as the browser simulator
// (othello_board_simulator_v2.html):
//   boot        LED color sweep
//   clear board pieces still on the board blink white until lifted
//   choose mode small "1" and "2" with a green cell under each:
//               piece under 1 = play the AI, piece under 2 = two players
//   show player big "1" (then "2"): who picks a color next
//   choose color 3x3 color grid on r3-r5, c3-c5 (red left out: red = wrong cell).
//               In AI mode the AI takes the complementary color.
//   setup       put a piece on each of the 4 glowing center cells
//   play        legal cells glow dimly; on the AI's turn its cell blinks fast
//               and a person puts a piece there
//   flipping    captured discs change color one by one
//   pass        the border blinks 3 times in the passing player's color
//   game over   the winner's discs blink, then the winner's big number shows;
//               lift all pieces for a new game
//
// Rules that apply everywhere:
//   - 3-blink rule: a piece counts only after its cell blinks 3 times with the
//     piece still on it (filters out a hand passing over the board)
//   - a piece on a cell where it does not belong blinks red until lifted
//   - a placed disc missing for over 1 s blinks until it is put back
//   - nothing counts while either of those is happening
//   - SW1 held 1 s: restart (back to the mode screen)
//   - SW1 short press: a piece was put on a cell whose sensor does not detect
//     (DEAD_CELLS below) when that cell is the one the game is waiting for
//
// Cell numbering: cell = row * 8 + col, r1c1 = 0, r8c8 = 63 (same as SensorState[]).

#ifndef OTHELLO_GAME_H
#define OTHELLO_GAME_H

#include <stdint.h>

// ---------------- settings ----------------
#define GAME_AI_LEVEL     3        // AI difficulty 1..5 (see othello_ai.h): 1 Beginner ... 5 Expert

#define BLINK_ON_MS       500      // general blink (pass, game over) = 500 ms on + 500 ms off
#define BLINK_OFF_MS      500
#define CONFIRM_MS        1500     // a piece must stay on this long before it counts
#define CONFIRM_BLINKS    3        // blinks shown while it waits (3 in 1.5 s = 500 ms each)
#define MISSING_MS        1000     // a placed disc gone this long = "put it back" alert
#define LATCH_PIECES      1        // 1 = once a piece counts, its sensor is ignored for the rest
                                   //     of the game (no "put it back" alert); 0 = keep checking
#define FLIP_STEP_MS      120      // time between flipped discs changing color
#define DIGIT_MS          1500     // how long the big "1"/"2" shows
#define BOOT_MS           1600     // LED sweep at power-up
#define PASS_BLINKS       3
#define CLEAR_STABLE_MS   400      // the board must stay empty this long
#define RESTART_HOLD_MS   1000     // hold SW1 this long to restart
#define OVER_BLINK_MS     4000     // winner's discs blink this long at game over
#define HINT_LEVEL        40       // brightness of legal-move hints (out of 255)
#define WAIT_LEVEL        70       // brightness of "put a piece here" cells

// Cells whose sensor never detects a piece. r2c6 (cell 13) reads near the
// top of its range even when empty on the current board. Use 0 for none.
#define DEAD_CELLS        ((uint64_t)1 << 13)

// ---------------- interface ----------------
// now_ms: millisecond clock. log: one line of text for the serial port (or 0).
void Game_Init(uint32_t (*now_ms)(void), void (*log)(const char *line));

// One step of the game. Call it every scan (about 30 times a second).
//   present[i] = 1 when cell i has a piece on it (raw scan result is fine:
//                the 3-blink rule filters hands)
//   sw1_down   = 1 while SW1 is held down
// On the AI's turn this call also runs the AI search, which takes up to the
// level's time limit (0.3 to 3 s).
void Game_Step(const uint8_t present[64], int sw1_down);

// Color each cell's LED should show right now, at full brightness (0..255).
void Game_Color(int cell, uint8_t *r, uint8_t *g, uint8_t *b);

// 1 while the game waits for the 4 starting pieces (they may all go on at once).
int Game_InSetup(void);

// Cells where the game is waiting for a new piece right now (setup cells, legal
// moves, the AI's cell); bit = row x 8 + column. Weak cells get the slow,
// more sensitive detection only here, so it can never cause a red error.
uint64_t Game_WaitMask(void);

// AI difficulty 1..5. Takes effect on the AI's next move.
void Game_SetLevel(int level);
int  Game_GetLevel(void);

// Name of the current step ("play", "AI thinking", ...), for debugging.
const char *Game_StateName(void);

#endif
