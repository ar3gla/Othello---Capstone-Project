// PC TEST: prints legal moves and flips so I could compare them with the Python game.
// Runs on a PC with gcc, not on the board.

// Plays random games with the C rules and prints every position + legal move set,
// so a Python script can check them against Parnia's game.py.
#include <stdio.h>
#include <stdlib.h>
#include "../firmware/othello_rules.h"
int main(void){
  srand(7);
  for(int g=0; g<300; g++){
    bb_t b=BIT(27)|BIT(36), w=BIT(28)|BIT(35); // black=1 human, white=2 AI ; d4/e5 white, e4/d5 black
    // game.py: board[3][3]=WHITE(27), [3][4]=BLACK(28), [4][3]=BLACK(35), [4][4]=WHITE(36)
    b=BIT(28)|BIT(35); w=BIT(27)|BIT(36);
    int p=1, passes=0;
    while(passes<2){
      bb_t me = p==1?b:w, op = p==1?w:b;
      bb_t m = Rules_Moves(me, op);
      printf("%d %llu %llu %llu\n", p, (unsigned long long)b, (unsigned long long)w, (unsigned long long)m);
      if(!m){ passes++; p=3-p; continue; }
      passes=0;
      int n=Rules_Count(m), k=rand()%n, c=-1;
      for(int i=0;i<64;i++) if(m&BIT(i)) { if(k--==0){c=i;break;} }
      bb_t f=Rules_Flips(me,op,c);
      me|=f|BIT(c); op&=~f;
      if(p==1){b=me;w=op;} else {w=me;b=op;}
      p=3-p;
    }
    printf("END\n");
  }
}
