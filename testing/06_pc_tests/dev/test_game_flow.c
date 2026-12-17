// PC TEST: plays full games on a fake board (fake clock and sensors) with the real game code.
// Runs on a PC with gcc, not on the board.

// Plays the board game on a simulated board: fake clock, fake sensors, real game code.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../firmware/othello_game.h"
#include "../firmware/othello_rules.h"

static uint32_t now_ms;
static uint32_t Now(void){ return now_ms++; }          // every clock read = 1 ms (AI included)
static char lastlog[200][80]; static int nlog;
static int ai_cell = -1, verbose = 0;
static void Log(const char *s){
  if(verbose) printf("    log: %s\n", s);
  if(nlog < 200) strncpy(lastlog[nlog++], s, 79);
  if(!strncmp(s, "AI chose r", 10)) ai_cell = (s[10]-'1')*8 + (s[12]-'1');
}
static uint8_t present[64]; static int sw;
static int fails = 0, checks = 0;
#define CHECK(c, msg) do{ checks++; if(!(c)){ fails++; printf("FAIL: %s (state %s)\n", msg, Game_StateName()); } }while(0)
static void run_ms(int ms){ for(int t = 0; t < ms; t += 33){ now_ms += 33; Game_Step(present, sw); } }
static int in(const char *st){ return !strcmp(Game_StateName(), st); }
static void wait_for(const char *st, int max_ms){ for(int t=0; t<max_ms && !in(st); t+=33){ now_ms+=33; Game_Step(present, sw);} }
static void color(int c, uint8_t *r, uint8_t *g, uint8_t *b){ Game_Color(c, r, g, b); }

static bb_t P1, P2;        // independent copy of the board

static void place(int cell){ present[cell] = 1; run_ms(3300); }

static int play_game(int mode, int pick_cell, int seed){
  srand(seed);
  memset(present, 0, sizeof present); sw = 0; ai_cell = -1;
  wait_for("choose mode", 5000);
  CHECK(in("choose mode"), "reached mode screen");
  // a hand passing over the AI mode cell for 1 s must not count
  present[49] = 1; run_ms(1000); present[49] = 0; run_ms(500);
  CHECK(in("choose mode"), "hand over mode cell ignored");
  int mc = mode == 1 ? 49 : 54;
  place(mc);
  CHECK(in("show player") || in("choose color"), "mode accepted after 3 blinks");
  present[mc] = 0;
  wait_for("choose color", 3000);
  // stray piece: red, blocks
  present[0] = 1; run_ms(4000);
  uint8_t r,g,b; color(0,&r,&g,&b);
  CHECK(in("choose color"), "stray piece blocks color pick");
  present[0] = 0;
  place(pick_cell); present[pick_cell] = 0;
  if(mode == 2){ wait_for("choose color", 3000); place(pick_cell == 18 ? 20 : 18); present[pick_cell == 18 ? 20 : 18] = 0; }
  run_ms(100);
  CHECK(in("place start pieces"), "setup after color");
  int centers[4] = {27, 28, 35, 36};
  for(int k=0;k<4;k++) place(centers[k]);
  run_ms(100);
  CHECK(in("play") || in("AI thinking"), "play after setup");
  P1 = BIT(28)|BIT(35); P2 = BIT(27)|BIT(36);
  int turn = 1, moves = 0, guard = 0;
  while(!in("game over") && guard++ < 400){
    if(in("AI thinking") || in("flipping") || in("pass")){ run_ms(33); continue; }
    if(!in("play")){ printf("unexpected state %s\n", Game_StateName()); fails++; break; }
    bb_t me = turn==1?P1:P2, op = turn==1?P2:P1, m = Rules_Moves(me, op);
    if(!m){ turn = 3-turn; continue; }        // the game shows a pass; our copy just switches
    int cell;
    if(mode == 1 && turn == 2){
      CHECK(ai_cell >= 0 && (m & BIT(ai_cell)), "AI picked a legal cell");
      cell = ai_cell; ai_cell = -1;
    } else {
      int n = Rules_Count(m), k = rand() % n; cell = -1;
      for(int i=0;i<64;i++) if(m & BIT(i)){ if(k--==0){ cell=i; break; } }
    }
    bb_t f = Rules_Flips(me, op, cell); me |= f|BIT(cell); op &= ~f;
    if(turn==1){P1=me;P2=op;} else {P2=me;P1=op;}
    if(cell == 13){ sw = 1; run_ms(100); sw = 0; run_ms(100); }   // dead cell: SW1 short press
    else place(cell);
    moves++;
    turn = 3 - turn;
    // after flips, check LED colors match our copy
    wait_for("play", 5000);
    if(in("play") || in("AI thinking")){
      uint8_t a[3], c1[3]={0}, c2[3]={0}; int got1=0, got2=0;
      for(int i=0;i<64;i++){ color(i,&a[0],&a[1],&a[2]);
        if(P1&BIT(i)){ if(!got1){memcpy(c1,a,3);got1=1;} else if(memcmp(c1,a,3)) { CHECK(0,"P1 disc colors differ"); break; } }
        if(P2&BIT(i)){ if(!got2){memcpy(c2,a,3);got2=1;} else if(memcmp(c2,a,3)) { CHECK(0,"P2 disc colors differ"); break; } } }
      CHECK(memcmp(c1,c2,3), "players have different colors");
    }
    // our turn tracking must follow the game's passes: resync from whose moves are legal
    bb_t m1 = Rules_Moves(P1,P2), m2 = Rules_Moves(P2,P1);
    if(turn==1 && !m1 && m2) turn=2; else if(turn==2 && !m2 && m1) turn=1;
  }
  wait_for("game over", 5000);
  CHECK(in("game over"), "game reached the end");
  int a = Rules_Count(P1), bcount = Rules_Count(P2);
  char want[40]; sprintf(want, "Game over. Player 1: %d discs", a);
  int found = 0; for(int i=0;i<nlog;i++) if(!strcmp(lastlog[i], want)) found = 1;
  CHECK(found, "final score matches an independent board");
  // lift all pieces -> new game
  memset(present, 0, sizeof present); run_ms(5000);
  CHECK(in("choose mode"), "lifting all pieces starts a new game");
  printf("  game (mode %d, seed %d): %d moves, final %d-%d\n", mode, seed, moves, a, bcount);
  nlog = 0;
  return 0;
}

int main(int argc, char **argv){
  verbose = argc > 1;
  Game_Init(Now, Log);
  for(int lvl = 1; lvl <= 3; lvl++){ Game_SetLevel(lvl); play_game(1, 19, lvl); }
  play_game(2, 18, 9);
  // SW1 hold = restart
  wait_for("choose mode", 5000); place(49); present[49]=0; wait_for("choose color", 3000);
  sw = 1; run_ms(1200); sw = 0; run_ms(600);
  CHECK(in("choose mode"), "SW1 hold restarts to mode screen");
  // white has no complement -> blue
  place(49); present[49]=0; wait_for("choose color", 3000); place(18); present[18]=0; run_ms(100);
  int blue=0; for(int i=0;i<nlog;i++) if(strstr(lastlog[i],"no complement")) blue=1;
  CHECK(blue, "white -> AI takes blue");
  printf("%d checks, %d failed\n", checks, fails);
  return fails != 0;
}
