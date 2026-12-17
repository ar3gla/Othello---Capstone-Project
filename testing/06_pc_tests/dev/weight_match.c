// PC TEST: plays weight tables against each other to pick the AI weights.
// Runs on a PC with gcc, not on the board.

// AI vs AI matches to pick the weight table. Same search for both sides,
// only the evaluation differs. Each opening is played twice with colors swapped.
#include <stdio.h>
#include <stdlib.h>
#include "../firmware/othello_ai.h"
static uint32_t zero(void){ return 0; }
typedef struct { const char *name; int8_t w[64]; int mob, ca; } ev_t;
static ev_t E[] = {
 {"A  Parnia ai.py (edges +2)",
  {4,-3,2,2,2,2,-3,4, -3,-4,-1,-1,-1,-1,-4,-3, 2,-1,1,0,0,1,-1,2, 2,-1,0,1,1,0,-1,2,
   2,-1,0,1,1,0,-1,2, 2,-1,1,0,0,1,-1,2, -3,-4,-1,-1,-1,-1,-4,-3, 4,-3,2,2,2,2,-3,4}, 2, 0},
 {"B  Alfredo Othello.c (mid edges +1)",
  {4,-3,2,1,1,2,-3,4, -3,-4,-1,-1,-1,-1,-4,-3, 2,-1,1,0,0,1,-1,2, 1,-1,0,1,1,0,-1,1,
   1,-1,0,1,1,0,-1,1, 2,-1,1,0,0,1,-1,2, -3,-4,-1,-1,-1,-1,-4,-3, 4,-3,2,1,1,2,-3,4}, 2, 0},
 {"C  Parnia + corner-aware X/C",
  {4,-3,2,2,2,2,-3,4, -3,-4,-1,-1,-1,-1,-4,-3, 2,-1,1,0,0,1,-1,2, 2,-1,0,1,1,0,-1,2,
   2,-1,0,1,1,0,-1,2, 2,-1,1,0,0,1,-1,2, -3,-4,-1,-1,-1,-1,-4,-3, 4,-3,2,2,2,2,-3,4}, 2, 1},
 {"D  Parnia x5 scale, mobility 4, corner-aware",
  {20,-15,10,10,10,10,-15,20, -15,-20,-5,-5,-5,-5,-20,-15, 10,-5,5,0,0,5,-5,10, 10,-5,0,5,5,0,-5,10,
   10,-5,0,5,5,0,-5,10, 10,-5,5,0,0,5,-5,10, -15,-20,-5,-5,-5,-5,-20,-15, 20,-15,10,10,10,10,-15,20}, 4, 1},
 {"E  classic table (corner 100), mobility 10, corner-aware",
  {100,-20,10,5,5,10,-20,100, -20,-50,-2,-2,-2,-2,-50,-20, 10,-2,1,1,1,1,-2,10, 5,-2,1,0,0,1,-2,5,
   5,-2,1,0,0,1,-2,5, 10,-2,1,1,1,1,-2,10, -20,-50,-2,-2,-2,-2,-50,-20, 100,-20,10,5,5,10,-20,100}, 10, 1},
 {"F  Parnia corners x5 (+20), mobility 2, corner-aware",
  {20,-3,2,2,2,2,-3,20, -3,-4,-1,-1,-1,-1,-4,-3, 2,-1,1,0,0,1,-1,2, 2,-1,0,1,1,0,-1,2,
   2,-1,0,1,1,0,-1,2, 2,-1,1,0,0,1,-1,2, -3,-4,-1,-1,-1,-1,-4,-3, 20,-3,2,2,2,2,-3,20}, 2, 1},
 {"G  classic, mobility 5, corner-aware",
  {100,-20,10,5,5,10,-20,100, -20,-50,-2,-2,-2,-2,-50,-20, 10,-2,1,1,1,1,-2,10, 5,-2,1,0,0,1,-2,5,
   5,-2,1,0,0,1,-2,5, 10,-2,1,1,1,1,-2,10, -20,-50,-2,-2,-2,-2,-50,-20, 100,-20,10,5,5,10,-20,100}, 5, 1},
 {"H  classic, mobility 20, corner-aware",
  {100,-20,10,5,5,10,-20,100, -20,-50,-2,-2,-2,-2,-50,-20, 10,-2,1,1,1,1,-2,10, 5,-2,1,0,0,1,-2,5,
   5,-2,1,0,0,1,-2,5, 10,-2,1,1,1,1,-2,10, -20,-50,-2,-2,-2,-2,-50,-20, 100,-20,10,5,5,10,-20,100}, 20, 1},
 {"I  classic, mobility 10, no corner-aware",
  {100,-20,10,5,5,10,-20,100, -20,-50,-2,-2,-2,-2,-50,-20, 10,-2,1,1,1,1,-2,10, 5,-2,1,0,0,1,-2,5,
   5,-2,1,0,0,1,-2,5, 10,-2,1,1,1,1,-2,10, -20,-50,-2,-2,-2,-2,-50,-20, 100,-20,10,5,5,10,-20,100}, 10, 0},
};
#define NE (int)(sizeof E/sizeof E[0])
static int play(int x, int y, bb_t b0, bb_t w0, int level){ // x plays black (first). returns disc diff for x
  bb_t s[3]; s[1]=b0; s[2]=w0; int p=1, passes=0;
  while(passes<2){
    bb_t me=s[p], op=s[3-p];
    if(!Rules_Moves(me,op)){ passes++; p=3-p; continue; }
    passes=0; ev_t *e=&E[p==1?x:y]; Ai_SetEval(e->w,e->mob,e->ca);
    ai_result_t r; Ai_Choose(me,op,level,zero,&r);
    bb_t f=Rules_Flips(me,op,r.cell); s[p]=me|f|BIT(r.cell); s[3-p]=op&~f; p=3-p;
  }
  return Rules_Count(s[1])-Rules_Count(s[2]);
}
int main(int argc,char**argv){
  int level=atoi(argv[1]), nopen=atoi(argv[2]), base=atoi(argv[3]);
  // openings: random 6 plies
  static bb_t ob[500], ow[500];
  srand(3);
  for(int o=0;o<nopen;o++){
    bb_t s[3]; s[1]=BIT(28)|BIT(35); s[2]=BIT(27)|BIT(36); int p=1;
    for(int k=0;k<6;k++){ bb_t m=Rules_Moves(s[p],s[3-p]); int n=Rules_Count(m), r=rand()%n, c=-1;
      for(int i=0;i<64;i++) if(m&BIT(i)){ if(r--==0){c=i;break;} }
      bb_t f=Rules_Flips(s[p],s[3-p],c); s[p]|=f|BIT(c); s[3-p]&=~f; p=3-p; }
    ob[o]=s[1]; ow[o]=s[2];
  }
  for(int x=0;x<NE;x++){ if(x==base) continue;
    int w=0,l=0,d=0,disc=0;
    for(int o=0;o<nopen;o++){
      int r1=play(x,base,ob[o],ow[o],level), r2=-play(base,x,ob[o],ow[o],level);
      int rr[2]={r1,r2}; for(int k=0;k<2;k++){ disc+=rr[k]; if(rr[k]>0)w++; else if(rr[k]<0)l++; else d++; }
    }
    printf("%-55s vs %c: W %3d  L %3d  D %2d  score %.1f%%  avg discs %+.1f\n", E[x].name, E[base].name[0], w,l,d, 100.0*(w+0.5*d)/(w+l+d), (double)disc/(2*nopen));
  }
}
