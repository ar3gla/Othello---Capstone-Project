// Author: Alfredo Regla
// Course: CECS 490A/B - Senior Capstone Design
// Project: Reversi-ously Smart (Othello+)
// File: game_logic.h - Othello rule engine

#ifndef GAME_LOGIC_H
#define GAME_LOGIC_H

#include <stdint.h>

#define EMPTY   0
#define PLAYER1 1
#define PLAYER2 2
#define BOARD_SIZE 8

void GameLogic_Init(uint8_t board[BOARD_SIZE][BOARD_SIZE]);
int  GameLogic_IsValidMove(uint8_t board[BOARD_SIZE][BOARD_SIZE], uint8_t player, uint8_t row, uint8_t col);
void GameLogic_MakeMove(uint8_t board[BOARD_SIZE][BOARD_SIZE], uint8_t player, uint8_t row, uint8_t col);
int  GameLogic_HasValidMoves(uint8_t board[BOARD_SIZE][BOARD_SIZE], uint8_t player);
int  GameLogic_IsGameOver(uint8_t board[BOARD_SIZE][BOARD_SIZE]);
void GameLogic_GetScore(uint8_t board[BOARD_SIZE][BOARD_SIZE], uint8_t *p1, uint8_t *p2);

#endif
