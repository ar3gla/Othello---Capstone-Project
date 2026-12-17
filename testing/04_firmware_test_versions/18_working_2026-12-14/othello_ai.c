// TEST CODE: version 18 (Dec 14): working version on Dec 14 with noise thresholds, pulsed emitters and drift tracking.
// This file: Minimax AI.

// File name: othello_ai.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Paris Talebi, Alfredo Regla, Gerald Calero, Hector TODO-last-name
//
// Description:
// Minimax with alpha-beta pruning (see othello_ai.h). The structure follows
// Parnia's Python ai.py: the AI maximizes, the human minimizes, and the
// board is scored as
//     score = positional weights (AI discs minus human discs)
//           + MOBILITY x (AI legal moves - human legal moves)
// Changes from ai.py:
//   - A side with no legal move passes and the search goes on (ai.py stopped there).
//   - A finished game scores the real result: disc difference x FINAL_UNIT.
//   - Both sides try their best squares first (ai.py ordered the human's worst first).
//   - Iterative deepening with a time limit, and difficulty levels.
//   - X- and C-squares next to a corner that is already taken stop counting
//     as dangerous (CORNER_AWARE), since that corner can no longer be given away.

#include "othello_ai.h"

// ---------------- evaluation settings ----------------

// Positional weights, cell = row * 8 + col.
// Picked by AI-vs-AI matches (same search, only the weights differ, every
// opening played with both colors). Against ai.py's table (corners +4,
// X -4, C -3, edges +2) this table plus mobility 10 won 89% of 300 games at
// depth 4 and 88% of 120 games at depth 6. Same idea as ai.py, stronger
// contrast: corners are worth far more, X-squares cost far more.
static const int8_t DEFAULT_WEIGHTS[64] = {
  100, -20,  10,   5,   5,  10, -20, 100,
  -20, -50,  -2,  -2,  -2,  -2, -50, -20,
   10,  -2,   1,   1,   1,   1,  -2,  10,
    5,  -2,   1,   0,   0,   1,  -2,   5,
    5,  -2,   1,   0,   0,   1,  -2,   5,
   10,  -2,   1,   1,   1,   1,  -2,  10,
  -20, -50,  -2,  -2,  -2,  -2, -50, -20,
  100, -20,  10,   5,   5,  10, -20, 100};

#define MOBILITY      10                   // points per extra legal move (ai.py used 2 with its smaller table)
#define CORNER_AWARE  1                    // 1 = X/C squares next to a taken corner count 0
#define FINAL_UNIT    10000                // a finished game: disc difference x this
#define INF           100000000

static const int8_t *Weight   = DEFAULT_WEIGHTS;
static int           Mobility = MOBILITY;
static int           CornerAware = CORNER_AWARE;

const ai_level_t AI_LEVELS[AI_LEVEL_MAX + 1] = {
  {"",          0,    0},
  {"Beginner",  1,  300},
  {"Easy",      2,  500},
  {"Medium",    4, 1000},
  {"Hard",      6, 2000},
  {"Expert",   12, 3000},
};

// The weight table grouped by value, so a side's positional score is a few
// bit counts instead of a loop over 64 cells. Built on first use.
#define MAX_GROUPS 16
static bb_t   GroupMask[MAX_GROUPS];
static int8_t GroupWeight[MAX_GROUPS];
static int    Groups = 0;

static void Build_Groups(void){
  int i, g;
  Groups = 0;
  for(i = 0; i < 64; i++){
    for(g = 0; g < Groups; g++) if(GroupWeight[g] == Weight[i]) break;
    if(g == Groups){
      if(Groups == MAX_GROUPS) continue;   // cannot happen with an 8-bit table of sane size
      GroupWeight[g] = Weight[i]; GroupMask[g] = 0; Groups++;
    }
    GroupMask[g] |= BIT(i);
  }
}

#ifdef AI_TUNING
void Ai_SetEval(const int8_t weights[64], int mobility, int corner_aware){
  Weight = weights; Mobility = mobility; CornerAware = corner_aware;
  Build_Groups();
}
#endif

// The X-square and two C-squares next to each corner.
static const uint8_t CORNER[4]     = { 0,  7, 56, 63};
static const uint8_t NEAR[4][3]    = {{ 9,  1,  8}, {14,  6, 15}, {49, 48, 57}, {54, 55, 62}};

int32_t Ai_Evaluate(bb_t ai, bb_t human){
  int32_t s = 0;
  int g, c, k;
  if(Groups == 0) Build_Groups();
  for(g = 0; g < Groups; g++){
    if(GroupWeight[g] == 0) continue;
    s += GroupWeight[g] * (Rules_Count(ai & GroupMask[g]) - Rules_Count(human & GroupMask[g]));
  }
  if(CornerAware){
    for(c = 0; c < 4; c++){
      if(((ai | human) & BIT(CORNER[c])) == 0) continue;
      for(k = 0; k < 3; k++){              // remove the X/C penalty next to a taken corner
        int n = NEAR[c][k];
        if(ai & BIT(n))         s -= Weight[n];
        else if(human & BIT(n)) s += Weight[n];
      }
    }
  }
  s += Mobility * (Rules_Count(Rules_Moves(ai, human)) - Rules_Count(Rules_Moves(human, ai)));
  return s;
}

static int32_t Final_Score(bb_t ai, bb_t human){
  return (int32_t)(Rules_Count(ai) - Rules_Count(human)) * FINAL_UNIT;
}

// ---------------- search ----------------

static uint32_t (*NowMs)(void);
static uint32_t StartMs, LimitMs, Nodes;
static int      Aborted, NoAbort;

static int Time_Up(void){
  if(NoAbort) return 0;                    // depth 1 always finishes
  if(Aborted) return 1;
  if((Nodes & 255) == 0 && (uint32_t)(NowMs() - StartMs) >= LimitMs) Aborted = 1;
  return Aborted;
}

// Put the moves in `moves` into list[], best squares (highest weight) first.
static int Order_Moves(bb_t moves, uint8_t *list){
  int n = 0, j;
  while(moves){
    int cell = Rules_First(moves);
    moves &= moves - 1;
    for(j = n; j > 0 && Weight[list[j - 1]] < Weight[cell]; j--) list[j] = list[j - 1];
    list[j] = (uint8_t)cell;
    n++;
  }
  return n;
}

// Minimax with alpha-beta pruning.
//   aiToMove = 1: AI's turn, maximize.  0: human's turn, minimize.
//   alpha: best score the AI can already guarantee
//   beta:  best score the human can already guarantee
// When beta <= alpha the rest of this branch cannot change the result.
static int32_t Minimax(bb_t ai, bb_t human, int depth, int32_t alpha, int32_t beta, int aiToMove, int passed){
  bb_t me  = aiToMove ? ai : human;
  bb_t opp = aiToMove ? human : ai;
  bb_t moves;
  uint8_t list[32];
  int n, i;
  int32_t best;

  Nodes++;
  if(Time_Up()) return 0;                  // result is thrown away by the caller

  moves = Rules_Moves(me, opp);
  if(moves == 0){
    if(passed) return Final_Score(ai, human);              // neither side can move: game over
    return Minimax(ai, human, depth, alpha, beta, !aiToMove, 1);   // pass, same depth
  }
  if(depth == 0) return Ai_Evaluate(ai, human);

  n = Order_Moves(moves, list);
  best = aiToMove ? -INF : INF;
  for(i = 0; i < n; i++){
    int cell = list[i];
    bb_t f = Rules_Flips(me, opp, cell);
    bb_t nme = me | f | BIT(cell), nopp = opp & ~f;
    int32_t v = aiToMove ? Minimax(nme, nopp, depth - 1, alpha, beta, 0, 0)
                         : Minimax(nopp, nme, depth - 1, alpha, beta, 1, 0);
    if(Aborted) return 0;
    if(aiToMove){
      if(v > best) best = v;
      if(best > alpha) alpha = best;
    } else {
      if(v < best) best = v;
      if(best < beta) beta = best;
    }
    if(beta <= alpha) break;               // cutoff
  }
  return best;
}

void Ai_Choose(bb_t ai, bb_t human, int level, uint32_t (*now_ms)(void), ai_result_t *out){
  uint8_t list[32];
  int n, i, depth, empties;
  int bestCell, maxDepth;

  if(level < AI_LEVEL_MIN) level = AI_LEVEL_MIN;
  if(level > AI_LEVEL_MAX) level = AI_LEVEL_MAX;
  if(Groups == 0) Build_Groups();

  NowMs = now_ms; StartMs = now_ms(); LimitMs = AI_LEVELS[level].time_ms;
  Nodes = 0; Aborted = 0;

  out->cell = -1; out->depth = 0; out->score = 0;
  n = Order_Moves(Rules_Moves(ai, human), list);
  if(n == 0){ out->nodes = 0; out->ms = 0; return; }
  bestCell = list[0];
  out->cell = bestCell;

  empties = 64 - Rules_Count(ai | human);
  maxDepth = AI_LEVELS[level].max_depth;
  if(maxDepth > empties) maxDepth = empties;   // deeper than the end of the game adds nothing

  // Iterative deepening: each finished depth gives a move; the next depth
  // tries that move first, which makes its pruning much better.
  for(depth = 1; depth <= maxDepth; depth++){
    int32_t alpha = -INF, best = -INF;
    int iterBest = bestCell;

    for(i = 0; i < n; i++){                // move the current best move to the front
      if(list[i] == bestCell){
        for(; i > 0; i--) list[i] = list[i - 1];
        list[0] = (uint8_t)bestCell;
        break;
      }
    }

    NoAbort = (depth == 1);
    for(i = 0; i < n; i++){
      int cell = list[i];
      bb_t f = Rules_Flips(ai, human, cell);
      int32_t v = Minimax(ai | f | BIT(cell), human & ~f, depth - 1, alpha, INF, 0, 0);
      if(Aborted && depth > 1) break;
      if(v > best){ best = v; iterBest = cell; }
      if(best > alpha) alpha = best;
    }
    if(Aborted && depth > 1) break;        // out of time: keep the last finished depth
    bestCell = iterBest;
    out->cell = bestCell; out->depth = depth; out->score = best;
  }
  NoAbort = 0;
  out->nodes = Nodes;
  out->ms = now_ms() - StartMs;
}
