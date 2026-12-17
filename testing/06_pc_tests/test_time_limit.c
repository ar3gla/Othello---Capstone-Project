// PC TEST: checks every AI level answers inside its time limit.
// Runs on a PC with gcc, not on the board.

// Each clock read = 10 ms (the AI reads the clock every 256 positions, about
// 10 ms on the 80 MHz board). Checks every level stops within its time limit.
#include <stdio.h>
#include "../firmware/othello_ai.h"
static uint32_t t; static uint32_t clk(void){ return t += 10; }
int main(void){
  bb_t ai = 0x0000081C3C180000ULL, hu = 0x0000340000040800ULL;  // a midgame position
  ai &= ~hu;
  int bad = 0;
  for(int lv=1; lv<=5; lv++){
    ai_result_t r; t = 0; Ai_Choose(ai, hu, lv, clk, &r);
    int ok = r.ms <= AI_LEVELS[lv].time_ms + 20 && r.cell >= 0;
    bad += !ok;
    printf("level %d %-8s: move r%dc%d, finished depth %d, %u positions, %u ms (limit %u) %s\n", lv, AI_LEVELS[lv].name,
      r.cell/8+1, r.cell%8+1, r.depth, r.nodes, r.ms, AI_LEVELS[lv].time_ms, ok?"ok":"OVER");
  }
  return bad;
}
