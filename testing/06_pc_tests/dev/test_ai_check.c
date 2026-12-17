// PC TEST: checks alpha-beta picks the same move as plain minimax.
// Runs on a PC with gcc, not on the board.

// 1) Alpha-beta result == plain minimax (no pruning) at the same depth.
// 2) Dumps positions + depth-4 scores (ai.py weights, corner_aware off) for a Python cross-check.
#include <stdio.h>
#include <stdlib.h>
#include "../firmware/othello_ai.h"
static uint32_t zero(void){ return 0; }
static const int8_t PY[64] = {
   4,-3,2,2,2,2,-3,4, -3,-4,-1,-1,-1,-1,-4,-3, 2,-1,1,0,0,1,-1,2, 2,-1,0,1,1,0,-1,2,
   2,-1,0,1,1,0,-1,2, 2,-1,1,0,0,1,-1,2, -3,-4,-1,-1,-1,-1,-4,-3, 4,-3,2,2,2,2,-3,4};
static int32_t plain(bb_t ai, bb_t hu, int d, int aiTo, int passed){
  bb_t me=aiTo?ai:hu, op=aiTo?hu:ai, m=Rules_Moves(me,op);
  if(!m){ if(passed) return (Rules_Count(ai)-Rules_Count(hu))*10000; return plain(ai,hu,d,!aiTo,1); }
  if(d==0) return Ai_Evaluate(ai,hu);
  int32_t best = aiTo? -100000000 : 100000000;
  for(int c=0;c<64;c++) if(m&BIT(c)){
    bb_t f=Rules_Flips(me,op,c), nm=me|f|BIT(c), no=op&~f;
    int32_t v = aiTo? plain(nm,no,d-1,0,0) : plain(no,nm,d-1,1,0);
    if(aiTo? v>best : v<best) best=v;
  }
  return best;
}
int main(void){
  Ai_SetEval(PY, 2, 0);
  srand(11); int ok=0, tot=0;
  FILE *f=fopen("/tmp/ai_pos.txt","w");
  for(int g=0; g<200; g++){
    bb_t hu=BIT(28)|BIT(35), ai=BIT(27)|BIT(36); int p=1;
    int plies = 4 + rand()%40;
    for(int k=0;k<plies;k++){
      bb_t me=p==1?hu:ai, op=p==1?ai:hu, m=Rules_Moves(me,op);
      if(!m){ p=3-p; m=Rules_Moves(p==1?hu:ai,p==1?ai:hu); if(!m) break; continue; }
      int n=Rules_Count(m), r=rand()%n, c=-1; for(int i=0;i<64;i++) if(m&BIT(i)){ if(r--==0){c=i;break;} }
      bb_t fl=Rules_Flips(me,op,c); me|=fl|BIT(c); op&=~fl;
      if(p==1){hu=me;ai=op;} else {ai=me;hu=op;} p=3-p;
    }
    if(!Rules_Moves(ai,hu)) continue;
    ai_result_t r; Ai_Choose(ai,hu,3,zero,&r);   // level 3 = depth 4, clock frozen
    int32_t ref=-100000000;
    bb_t m=Rules_Moves(ai,hu);
    for(int c=0;c<64;c++) if(m&BIT(c)){ bb_t fl=Rules_Flips(ai,hu,c); int32_t v=plain(ai|fl|BIT(c),hu&~fl,3,0,0); if(v>ref) ref=v; }
    tot++; if(ref==r.score && r.depth==(64-Rules_Count(ai|hu)<4?64-Rules_Count(ai|hu):4)) ok++;
    fprintf(f,"%llu %llu %d %d\n",(unsigned long long)hu,(unsigned long long)ai,r.score,r.cell);
  }
  fclose(f);
  printf("alpha-beta == plain minimax: %d / %d\n", ok, tot);
}
