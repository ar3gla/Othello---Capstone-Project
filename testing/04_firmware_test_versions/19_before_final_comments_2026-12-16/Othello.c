// TEST CODE: version 19 (Dec 16): last working version before I cleaned up the comments (off-on-off reading).
// This file: first Othello game code on the board.

// File name: Othello.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Othello game logic: human (black, moves first) against the AI (white).
// The sensors only tell whether a cell holds a piece, so the game keeps track
// of each piece's color itself and shows it on the LED under that cell.
//
// Game flow:
//   SETUP     The four center cells blink until a piece is on each of them.
//   HUMAN     Legal moves glow dim yellow. Placing a piece on one of them
//             plays that move. A piece on any other cell blinks red until it
//             is taken off.
//   AI        The AI picks its move with Minimax and alpha-beta pruning,
//             then its cell blinks in the AI color until a piece is placed
//             there (or SW1 is pressed).
//   FLIPS     After every move, the pieces that changed color blink for about
//             a second, so the player can flip them if the discs are two-sided.
//   GAME OVER The winner's pieces blink. Press reset for a new game.
// A player with no legal move passes automatically.
//
// AI evaluation (from the project report):
//   score = sum of positional weights (AI pieces minus human pieces)
//         + 2 x (AI legal moves - human legal moves)
// with a large bonus or penalty for a finished game.

#include <stdint.h>
#include "Othello.h"

#define EMPTY  0
#define HUMAN  1                           // black, moves first
#define AI     2                           // white

#define OTHER(p)  (3 - (p))

// LED colors. Kept dim so a full board does not draw too much current.
#define HUMAN_R  80
#define HUMAN_G  0
#define HUMAN_B  80
#define AI_R     0
#define AI_G     70
#define AI_B     40
#define HINT_R   10
#define HINT_G   8
#define HINT_B   0
#define WARN_R   100
#define WARN_G   0
#define WARN_B   0

#define FLIP_TICKS  30                     // how long flipped pieces blink, in loops (~1 s)

enum {S_SETUP, S_HUMAN, S_AI_THINK, S_AI_PLACE, S_OVER};

static int8_t  Board[64];
static int     State;
static int     AITarget;                   // cell the AI wants a piece on
static uint8_t Flipped[64];                // pieces that just changed color
static uint32_t FlipUntil;
static uint8_t Present[64];                // last sensor input
static uint32_t Tick;
static int     Winner;                     // HUMAN, AI or 0 for a tie

// Positional weights: corners +4, X-squares -4, edges +2, C-squares -3.
static const int8_t Weight[64] = {
   4, -3,  2,  1,  1,  2, -3,  4,
  -3, -4, -1, -1, -1, -1, -4, -3,
   2, -1,  1,  0,  0,  1, -1,  2,
   1, -1,  0,  1,  1,  0, -1,  1,
   1, -1,  0,  1,  1,  0, -1,  1,
   2, -1,  1,  0,  0,  1, -1,  2,
  -3, -4, -1, -1, -1, -1, -4, -3,
   4, -3,  2,  1,  1,  2, -3,  4};

static const int8_t DR[8] = {-1, -1, -1,  0, 0,  1, 1, 1};
static const int8_t DC[8] = {-1,  0,  1, -1, 1, -1, 0, 1};


// ---- Rules ----

// How many pieces a move at cell would flip in one direction.
static int Flips_Dir(const int8_t *b, int cell, int player, int d){
  int r = cell / 8 + DR[d], c = cell % 8 + DC[d], n = 0;
  int opp = OTHER(player);
  while(r >= 0 && r < 8 && c >= 0 && c < 8 && b[r * 8 + c] == opp){
    r += DR[d]; c += DC[d]; n++;
  }
  if(n == 0 || r < 0 || r > 7 || c < 0 || c > 7 || b[r * 8 + c] != player) return 0;
  return n;
}

static int Is_Legal(const int8_t *b, int cell, int player){
  int d;
  if(b[cell] != EMPTY) return 0;
  for(d = 0; d < 8; d++){
    if(Flips_Dir(b, cell, player, d)) return 1;
  }
  return 0;
}

// Play a move. Marks flipped pieces in mark[] when it is not 0.
static void Apply(int8_t *b, int cell, int player, uint8_t *mark){
  int d, k;
  for(d = 0; d < 8; d++){
    int n = Flips_Dir(b, cell, player, d);
    int r = cell / 8, c = cell % 8;
    for(k = 0; k < n; k++){
      r += DR[d]; c += DC[d];
      b[r * 8 + c] = (int8_t)player;
      if(mark) mark[r * 8 + c] = 1;
    }
  }
  b[cell] = (int8_t)player;
}

static int Count_Moves(const int8_t *b, int player){
  int i, n = 0;
  for(i = 0; i < 64; i++) if(Is_Legal(b, i, player)) n++;
  return n;
}


// ---- AI ----

static int Evaluate(const int8_t *b){
  int i, s = 0;
  for(i = 0; i < 64; i++){
    if(b[i] == AI)         s += Weight[i];
    else if(b[i] == HUMAN) s -= Weight[i];
  }
  return s + 2 * (Count_Moves(b, AI) - Count_Moves(b, HUMAN));
}

static int Final_Score(const int8_t *b){
  int i, s = 0;
  for(i = 0; i < 64; i++){
    if(b[i] == AI) s++;
    else if(b[i] == HUMAN) s--;
  }
  return s * 1000;
}

// Minimax with alpha-beta pruning. AI maximizes, human minimizes.
static int Minimax(const int8_t *b, int depth, int alpha, int beta, int player, int passed){
  int8_t next[64];
  int i, any = 0, best;

  if(depth == 0) return Evaluate(b);

  best = (player == AI) ? -1000000 : 1000000;
  for(i = 0; i < 64; i++){
    int v, k;
    if(!Is_Legal(b, i, player)) continue;
    any = 1;
    for(k = 0; k < 64; k++) next[k] = b[k];
    Apply(next, i, player, 0);
    v = Minimax(next, depth - 1, alpha, beta, OTHER(player), 0);
    if(player == AI){
      if(v > best) best = v;
      if(best > alpha) alpha = best;
    } else {
      if(v < best) best = v;
      if(best < beta) beta = best;
    }
    if(alpha >= beta) break;
  }

  if(!any){
    if(passed) return Final_Score(b);              // neither side can move: game over
    return Minimax(b, depth - 1, alpha, beta, OTHER(player), 1);   // pass
  }
  return best;
}

// Best move for the AI, or -1 when it has none.
static int AI_Choose(void){
  int8_t next[64];
  int i, k, bestCell = -1, best = -1000000;
  for(i = 0; i < 64; i++){
    int v;
    if(!Is_Legal(Board, i, AI)) continue;
    for(k = 0; k < 64; k++) next[k] = Board[k];
    Apply(next, i, AI, 0);
    v = Minimax(next, AI_DEPTH - 1, -1000000, 1000000, HUMAN, 0);
    if(v > best){ best = v; bestCell = i; }
  }
  return bestCell;
}


// ---- Game flow ----

static void Game_Over(void){
  int i, s = 0;
  for(i = 0; i < 64; i++){
    if(Board[i] == AI) s++;
    else if(Board[i] == HUMAN) s--;
  }
  Winner = (s > 0) ? AI : (s < 0) ? HUMAN : 0;
  State = S_OVER;
}

// Whose turn is next after `player` moved (handles passes and the end).
static void Next_Turn(int player){
  int opp = OTHER(player);
  if(Count_Moves(Board, opp)){
    State = (opp == HUMAN) ? S_HUMAN : S_AI_THINK;
  } else if(Count_Moves(Board, player)){
    State = (player == HUMAN) ? S_HUMAN : S_AI_THINK;   // opponent passes
  } else {
    Game_Over();
  }
}

static void Mark_Flips(int8_t *b, int cell, int player){
  int i;
  for(i = 0; i < 64; i++) Flipped[i] = 0;
  Apply(b, cell, player, Flipped);
  FlipUntil = Tick + FLIP_TICKS;
}

void Othello_Init(void){
  int i;
  for(i = 0; i < 64; i++){ Board[i] = EMPTY; Flipped[i] = 0; }
  Board[3 * 8 + 3] = AI;                   // d4 white
  Board[4 * 8 + 4] = AI;                   // e5 white
  Board[3 * 8 + 4] = HUMAN;                // e4 black
  Board[4 * 8 + 3] = HUMAN;                // d5 black
  State = S_SETUP;
  AITarget = -1;
  FlipUntil = 0;
  Winner = 0;
}

void Othello_Step(const uint8_t present[64], int confirm, uint32_t tick){
  int i, newCell = -1, newCount = 0;

  Tick = tick;
  for(i = 0; i < 64; i++){
    Present[i] = present[i];
    if(present[i] && Board[i] == EMPTY){ newCell = i; newCount++; }
  }

  switch(State){
    case S_SETUP: {
      int ready = 1;
      for(i = 0; i < 64; i++){
        if(Board[i] != EMPTY && !present[i]) ready = 0;   // a center piece is missing
      }
      if(ready && newCount == 0) State = S_HUMAN;
      break;
    }

    case S_HUMAN:
      if(!Count_Moves(Board, HUMAN)){ Next_Turn(HUMAN); break; }   // human must pass
      if(newCount == 1 && Is_Legal(Board, newCell, HUMAN)){
        Mark_Flips(Board, newCell, HUMAN);
        Next_Turn(HUMAN);
      }
      break;

    case S_AI_THINK:
      AITarget = AI_Choose();
      if(AITarget < 0){ Next_Turn(AI); break; }               // AI must pass
      State = S_AI_PLACE;
      break;

    case S_AI_PLACE:
      if(present[AITarget] || confirm){
        Mark_Flips(Board, AITarget, AI);
        AITarget = -1;
        Next_Turn(AI);
      }
      break;

    case S_OVER:
    default:
      break;
  }
}

void Othello_Color(int cell, uint8_t *r, uint8_t *g, uint8_t *b){
  int blinkOn = ((Tick / 8) & 1) == 0;    // about 4 blinks per second
  int fastOn  = ((Tick / 4) & 1) == 0;
  int piece   = Board[cell];

  *r = 0; *g = 0; *b = 0;

  // Game over: the winner's pieces blink (both colors blink on a tie).
  if(State == S_OVER){
    if(piece == EMPTY) return;
    if((piece == Winner || Winner == 0) && !blinkOn) return;
    if(piece == HUMAN){ *r = HUMAN_R; *g = HUMAN_G; *b = HUMAN_B; }
    else              { *r = AI_R;    *g = AI_G;    *b = AI_B; }
    return;
  }

  // A piece on a cell where it does not belong: blink red until it is removed.
  if(piece == EMPTY && Present[cell] && cell != AITarget){
    if(State == S_SETUP || State == S_HUMAN || State == S_AI_PLACE){
      if(fastOn){ *r = WARN_R; *g = WARN_G; *b = WARN_B; }
      return;
    }
  }

  // The AI's chosen cell blinks in the AI color.
  if(State == S_AI_PLACE && cell == AITarget){
    if(blinkOn){ *r = AI_R; *g = AI_G; *b = AI_B; }
    return;
  }

  if(piece != EMPTY){
    // Setup: center cells blink until their piece is placed.
    if(State == S_SETUP && !Present[cell] && !blinkOn) return;
    // Pieces that just flipped blink for a moment.
    if(Flipped[cell] && Tick < FlipUntil && !fastOn) return;
    if(piece == HUMAN){ *r = HUMAN_R; *g = HUMAN_G; *b = HUMAN_B; }
    else              { *r = AI_R;    *g = AI_G;    *b = AI_B; }
    return;
  }

  // Human's turn: legal moves glow dim yellow.
  if(State == S_HUMAN && Is_Legal(Board, cell, HUMAN)){
    *r = HINT_R; *g = HINT_G; *b = HINT_B;
  }
}
