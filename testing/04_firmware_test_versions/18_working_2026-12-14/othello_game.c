// TEST CODE: version 18 (Dec 14): working version on Dec 14 with noise thresholds, pulsed emitters and drift tracking.
// This file: game flow (menus, turns, LEDs).

// File name: othello_game.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Paris Talebi, Alfredo Regla, Gerald Calero, Hector TODO-last-name
//
// Description:
// Game flow for the Othello board (see othello_game.h for the steps and rules).
// Player 1 is black and moves first. In AI mode player 2 is the AI.
// The sensors only say whether a cell holds a piece, not its color, so the
// game remembers every disc's owner and shows it on the LED under that cell.

#include "othello_game.h"
#include "othello_rules.h"
#include "othello_ai.h"

#define BLINK_PERIOD  (BLINK_ON_MS + BLINK_OFF_MS)
#define CONFIRM_PERIOD (CONFIRM_MS / CONFIRM_BLINKS)   // one blink while a piece is confirming

// ---------------- colors ----------------
typedef struct { uint8_t r, g, b; } rgb_t;

// Colors for the rainbow sweep at power-up (the color menu uses 64 hues, see Hue_RGB).
static const rgb_t PALETTE[9] = {
  {255, 255, 255},  // white
  {255, 190,   0},  // yellow
  {255,  70,   0},  // orange
  {  0, 255,  30},  // green
  {  0, 255, 200},  // cyan
  {  0, 120, 255},  // sky blue
  {  0,   0, 255},  // blue
  {140,   0, 255},  // purple
  {255,   0, 150},  // pink
};
static const rgb_t RED   = {255,   0,   0};
static const rgb_t WHITE = {255, 255, 255};
static const rgb_t GREEN = {  0, 255,   0};
static const rgb_t OFF   = {  0,   0,   0};

// Big 8x8 digits (bit 7 = column 1) and small 3x5 digits (bit 2 = left column).
static const uint8_t BIG_DIGIT[3][8] = {
  {0},
  {0x18, 0x38, 0x58, 0x18, 0x18, 0x18, 0x7E, 0x00},
  {0x3C, 0x66, 0x06, 0x0C, 0x18, 0x30, 0x60, 0x7E}};
static const uint8_t SMALL_DIGIT[3][5] = {
  {0},
  {2, 6, 2, 2, 7},
  {7, 1, 7, 4, 7}};
#define MODE_CELL_AI   49          // r7c2, under the small "1"
#define MODE_CELL_2P   54          // r7c7, under the small "2"

#define CENTER_CELLS   (BIT(27) | BIT(28) | BIT(35) | BIT(36))
#define BORDER_CELLS   0xFF818181818181FFULL

// ---------------- state ----------------
enum { S_BOOT, S_CLEAR, S_MODE, S_SHOW_PLAYER, S_COLOR, S_SETUP, S_PLAY,
       S_AI_THINK, S_FLIP, S_PASS, S_OVER };
static const char *const STATE_NAME[] = {
  "boot", "clear board", "choose mode", "show player", "choose color",
  "place start pieces", "play", "AI thinking", "flipping", "pass", "game over"};

static uint32_t (*Now)(void);
static void     (*Log)(const char *line);

static int      State;
static uint32_t StateT;            // when the current step started
static uint32_t T;                 // time of this Game_Step
static int      Mode;              // 0 = not chosen, 1 = vs AI, 2 = two players
static int      Picker;            // player picking a color
static int      PalIdx[3];         // palette index of each player's color (-1 = not a palette color)
static rgb_t    PColor[3];         // each player's color
static bb_t     Disc[3];           // each player's discs
static bb_t     Placed;            // cells where a physical disc should be sitting
static bb_t     Present;           // cells with a piece this scan
static int      Turn;
static int      Level = GAME_AI_LEVEL;
static int      AiTarget;          // cell the AI picked, -1 = none
static rgb_t    Frame[64];

// 3-blink confirm
static int      Pend;              // cell being confirmed, -1 = none
static uint32_t PendT;
static bb_t     SetupWait;         // start pieces being confirmed (each has its own timer)
static uint32_t SetupT[64];
static bb_t     ErrMask;           // pieces where they do not belong (blink red)
static bb_t     MissMask;          // placed discs missing for over MISSING_MS
static uint32_t MissT[64];
static bb_t     MissStarted;

// flips
static uint8_t  FlipList[24];
static int      FlipN, FlipPlayer;

static int      PassPlayer;
static int      Winner;            // 0 = tie
static uint32_t EmptyT;            // board empty since (clear / game over)
static int      WasEmpty;

// SW1
static int      SwWas, SwHeld;
static uint32_t SwT;
static int      SwShort;           // a short press finished this step

// ---------------- helpers ----------------

static void Go(int s){ State = s; StateT = T; Pend = -1; }
static uint32_t Since(uint32_t t){ return T - t; }

static void Say(const char *a){ if(Log) Log(a); }

// "<text>r3c4" or "<text>r3c4<tail>"
static void Say_Cell(const char *text, int cell, const char *tail){
  char buf[64];
  int n = 0;
  while(*text && n < 50) buf[n++] = *text++;
  buf[n++] = 'r'; buf[n++] = (char)('1' + cell / 8);
  buf[n++] = 'c'; buf[n++] = (char)('1' + cell % 8);
  while(tail && *tail && n < 63) buf[n++] = *tail++;
  buf[n] = 0;
  Say(buf);
}

static void Say_Num(const char *text, int v, const char *tail){
  char buf[64], d[6];
  int n = 0, k = 0;
  while(*text && n < 40) buf[n++] = *text++;
  if(v < 0){ buf[n++] = '-'; v = -v; }
  do{ d[k++] = (char)('0' + v % 10); v /= 10; }while(v && k < 6);
  while(k) buf[n++] = d[--k];
  while(tail && *tail && n < 63) buf[n++] = *tail++;
  buf[n] = 0;
  Say(buf);
}

static rgb_t Scale(rgb_t c, int level){
  rgb_t o;
  o.r = (uint8_t)(c.r * level / 255);
  o.g = (uint8_t)(c.g * level / 255);
  o.b = (uint8_t)(c.b * level / 255);
  return o;
}

static int Blink(uint32_t start, uint32_t period){        // 1 for the first half of each period
  return (Since(start) % period) < period / 2;
}

static int AI_Player(int p){ return Mode == 1 && p == 2; }

// ---------------- 64-color rainbow menu ----------------
// Every cell shows its own color, in rainbow order across the rows (r1c1
// orange ... r8c8 pink). Reds are left out: red means "wrong cell".
#define HUE_FIRST   25             // degrees: orange
#define HUE_LAST    330            // degrees: pink
#define RED_BAND    25             // hues within this many degrees of red are not used
#define NEAR_STEPS  4              // in 2-player mode, colors this close to player 1's are blocked

static rgb_t Hue_RGB(int hue){     // full-brightness color for a hue, 0..359 degrees
  rgb_t o;
  int x;
  hue %= 360;
  if(hue < 0) hue += 360;
  x = (hue % 60) * 255 / 60;
  switch(hue / 60){
    case 0:  o.r = 255;               o.g = (uint8_t)x;         o.b = 0;   break;
    case 1:  o.r = (uint8_t)(255 - x); o.g = 255;               o.b = 0;   break;
    case 2:  o.r = 0;                 o.g = 255;               o.b = (uint8_t)x; break;
    case 3:  o.r = 0;                 o.g = (uint8_t)(255 - x); o.b = 255; break;
    case 4:  o.r = (uint8_t)x;         o.g = 0;                 o.b = 255; break;
    default: o.r = 255;               o.g = 0;                 o.b = (uint8_t)(255 - x); break;
  }
  return o;
}

static int Cell_Hue(int cell){     // the menu color of a cell, in degrees
  return HUE_FIRST + cell * (HUE_LAST - HUE_FIRST) / 63;
}

// The AI's color: the opposite side of the color wheel, moved out of the reds.
static rgb_t Complement_Hue(int hue){
  int h = (hue + 180) % 360;
  if(h < RED_BAND)       h = RED_BAND;
  if(h > 360 - RED_BAND) h = 360 - RED_BAND;
  return Hue_RGB(h);
}

static bb_t Color_Choices(void){   // menu cells the current picker may use
  bb_t ok = ~(bb_t)0;
  int i;
  if(PalIdx[1] >= 0)               // player 2 can't take player 1's color or ones close to it
    for(i = 0; i < 64; i++)
      if(i - PalIdx[1] <= NEAR_STEPS && PalIdx[1] - i <= NEAR_STEPS) ok &= ~BIT(i);
  return ok;
}

// ---------------- 3-blink confirm ----------------

// Watches for a new piece on one of the `allowed` cells.
// Returns the cell once its piece has stayed on for CONFIRM_BLINKS blinks, else -1.
// Pieces anywhere else are marked as errors; placed discs that went missing
// are marked too. Nothing is confirmed while there is an error.
static int Confirm(bb_t allowed){
  bb_t newPieces = Present & ~Placed;
  bb_t cand = newPieces & allowed;
  int i;

  // placed discs that are missing (cells that never detect are skipped).
  // With LATCH_PIECES a counted piece is never checked again, so its sensor
  // flickering can't stop the game.
  for(i = 0; i < 64; i++){
    bb_t b = BIT(i);
    if(!LATCH_PIECES && (Placed & b) && !(Present & b) && !(DEAD_CELLS & b)){
      if(!(MissStarted & b)){ MissStarted |= b; MissT[i] = T; }
      else if(Since(MissT[i]) >= MISSING_MS) MissMask |= b;
    } else {
      MissStarted &= ~b; MissMask &= ~b;
    }
  }
  ErrMask = newPieces & ~allowed;

  if(ErrMask || MissMask || Rules_Count(cand) > 1){        // error, or a hand over several cells
    Pend = -1;
    return -1;
  }

  // SW1 short press: the piece went on a cell whose sensor does not detect
  if(SwShort && (allowed & DEAD_CELLS & ~Placed)){
    Pend = -1;
    return Rules_First(allowed & DEAD_CELLS & ~Placed);
  }

  if(cand == 0){ Pend = -1; return -1; }
  i = Rules_First(cand);
  if(i != Pend){ Pend = i; PendT = T; return -1; }
  if(Since(PendT) >= CONFIRM_MS){ Pend = -1; return i; }
  return -1;
}

// ---------------- game steps ----------------

static void New_Game_Board(void){
  Disc[1] = BIT(28) | BIT(35);             // player 1 (black): e4, d5
  Disc[2] = BIT(27) | BIT(36);             // player 2 (white): d4, e5
  Placed = 0; MissStarted = 0; MissMask = 0; ErrMask = 0; SetupWait = 0;
  AiTarget = -1; Turn = 1;
}

static void Start_Clear(void){
  Mode = 0; PalIdx[1] = PalIdx[2] = -1;
  New_Game_Board();
  Disc[1] = Disc[2] = 0;
  WasEmpty = 0;
  Go(S_CLEAR);
}

static void Start_Turn(void){
  if(AI_Player(Turn)){
    Go(S_AI_THINK);
    Say("AI is thinking...");
  } else {
    Go(S_PLAY);
  }
}

// After `p` moved: next turn, a pass, or the end.
static void Next_Turn(int p){
  int o = 3 - p;
  if(Rules_Moves(Disc[o], Disc[p])){ Turn = o; Start_Turn(); return; }
  if(Rules_Moves(Disc[p], Disc[o])){
    PassPlayer = o; Turn = p;
    Say_Num("Player ", o, " has no legal move: pass");
    Go(S_PASS);
    return;
  }
  {
    int a = Rules_Count(Disc[1]), b = Rules_Count(Disc[2]);
    Winner = (a > b) ? 1 : (b > a) ? 2 : 0;
    Say_Num("Game over. Player 1: ", a, " discs");
    Say_Num("           Player 2: ", b, " discs");
    Say(Winner == 1 ? "  -> player 1 wins" : Winner == 2 ? "  -> player 2 wins" : "  -> tie");
    WasEmpty = 0;
    Go(S_OVER);
  }
}

// Play a move and start the flip animation.
static void Play_Move(int p, int cell){
  bb_t f = Rules_Flips(Disc[p], Disc[3 - p], cell);
  int i, d, k;
  Disc[p] |= f | BIT(cell);
  Disc[3 - p] &= ~f;
  Placed |= BIT(cell);
  // flipped discs change color one by one, nearest to the new disc first
  FlipN = 0;
  for(d = 1; d < 8; d++){
    for(i = 0; i < 64; i++){
      int dr = i / 8 - cell / 8, dc = i % 8 - cell % 8;
      if(dr < 0) dr = -dr;
      if(dc < 0) dc = -dc;
      k = dr > dc ? dr : dc;
      if(k == d && (f & BIT(i)) && FlipN < 24) FlipList[FlipN++] = (uint8_t)i;
    }
  }
  FlipPlayer = p;
  Say_Cell(AI_Player(p) ? "AI move placed at " : (p == 1 ? "Player 1 move at " : "Player 2 move at "), cell, 0);
  Go(S_FLIP);
}

static void Step_Clear(void){
  if(Present){ WasEmpty = 0; return; }
  if(!WasEmpty){ WasEmpty = 1; EmptyT = T; return; }
  if(Since(EmptyT) >= CLEAR_STABLE_MS){
    Say("Board cleared, new game");
    Say("Choose a mode: piece under 1 = vs AI, under 2 = two players");
    Go(S_MODE);
  }
}

static void Step_Mode(void){
  int c = Confirm(BIT(MODE_CELL_AI) | BIT(MODE_CELL_2P));
  if(c < 0) return;
  Mode = (c == MODE_CELL_AI) ? 1 : 2;
  Say(Mode == 1 ? "Mode: 1 player (vs AI)" : "Mode: 2 players");
  if(Mode == 1){
    Say_Num("AI level ", Level, "");
  }
  Picker = 1;
  Go(S_SHOW_PLAYER);
}

static void Step_Color(void){
  int c = Confirm(Color_Choices());
  if(c < 0) return;
  PalIdx[Picker] = c;                              // the menu cell = the color
  PColor[Picker] = Hue_RGB(Cell_Hue(c));
  Say_Num("Player ", Picker, " picked a color");
  if(Picker == 1 && Mode == 2){ Picker = 2; Go(S_SHOW_PLAYER); return; }
  if(Mode == 1){
    PColor[2] = Complement_Hue(Cell_Hue(c));
    Say("AI took the complementary color");
    PalIdx[2] = -1;
  }
  New_Game_Board();
  Say("Place the 4 starting pieces on the glowing cells");
  Go(S_SETUP);
}

// The 4 starting pieces can go on together: each center cell has its own
// timer and counts once its piece has stayed on for CONFIRM_MS.
static void Step_Setup(void){
  int i;
  ErrMask  = Present & ~CENTER_CELLS;               // pieces off the center blink red
  MissMask = 0;
  for(i = 0; i < 64; i++){
    bb_t b = BIT(i);
    if(!(CENTER_CELLS & b)) continue;
    if(!(Present & b) && !(DEAD_CELLS & b)){        // not seen right now
      if(!LATCH_PIECES) Placed &= ~b;               // (latched: a counted piece stays counted)
      SetupWait &= ~b;
    } else if(!(Placed & b) && (Present & b)){
      if(!(SetupWait & b)){ SetupWait |= b; SetupT[i] = T; }
      else if(Since(SetupT[i]) >= CONFIRM_MS){ Placed |= b; SetupWait &= ~b; }
    }
  }
  if(ErrMask){ SetupWait = 0; return; }             // wait until the stray piece is removed
  if(Placed == CENTER_CELLS){
    SetupWait = 0;
    Say("Game start! Player 1 goes first");
    Turn = 1;
    Start_Turn();
  }
}

static void Step_Play(void){
  bb_t allowed = (AiTarget >= 0) ? BIT(AiTarget) : Rules_Moves(Disc[Turn], Disc[3 - Turn]);
  int c = Confirm(allowed);
  if(c < 0) return;
  AiTarget = -1;
  Play_Move(Turn, c);
}

static uint32_t Clock(void){ return Now(); }

static void Step_AI(void){
  ai_result_t r;
  Ai_Choose(Disc[2], Disc[1], Level, Clock, &r);
  T = Now();
  if(r.cell < 0){ Next_Turn(2); return; }     // cannot happen: Next_Turn checks first
  AiTarget = r.cell;
  Say_Cell("AI chose ", r.cell, "");
  Say_Num("  depth ", r.depth, "");
  Say_Num("  time ms ", (int)r.ms, "");
  Go(S_PLAY);
}

static void Step_Flip(void){
  Confirm(0);                                  // keep watching for missing/extra pieces
  if(Since(StateT) >= (uint32_t)(FlipN + 1) * FLIP_STEP_MS) Next_Turn(FlipPlayer);
}

static void Step_Pass(void){
  if(Since(StateT) >= PASS_BLINKS * BLINK_PERIOD) Start_Turn();
}

static void Step_Over(void){
  if(Present){ WasEmpty = 0; return; }
  if(!WasEmpty){ WasEmpty = 1; EmptyT = T; return; }
  if(Since(EmptyT) >= CLEAR_STABLE_MS && Since(StateT) >= OVER_BLINK_MS){
    Start_Clear();
    WasEmpty = 1; EmptyT = T - CLEAR_STABLE_MS;   // already empty
  }
}

// ---------------- drawing ----------------

static void Draw_Big(int digit, rgb_t c){
  int r, col;
  for(r = 0; r < 8; r++)
    for(col = 0; col < 8; col++)
      if(BIG_DIGIT[digit][r] & (0x80 >> col)) Frame[r * 8 + col] = c;
}

static void Draw_Small(int digit, int left, rgb_t c){
  int r, col;
  for(r = 0; r < 5; r++)
    for(col = 0; col < 3; col++)
      if(SMALL_DIGIT[digit][r] & (4 >> col)) Frame[(r + 1) * 8 + left + col] = c;
}

static void Draw_Discs(void){
  int i;
  for(i = 0; i < 64; i++){
    if(Disc[1] & BIT(i)) Frame[i] = PColor[1];
    else if(Disc[2] & BIT(i)) Frame[i] = PColor[2];
  }
}

// Errors on top of everything: extra pieces blink red, missing discs blink fast.
static void Draw_Errors(void){
  int i, fast = Blink(0, 250);
  for(i = 0; i < 64; i++){
    if(ErrMask & BIT(i))  Frame[i] = fast ? RED : OFF;
    if(MissMask & BIT(i)) { if(!fast) Frame[i] = OFF; }
  }
}

// The cell being confirmed blinks in color c.
static void Draw_Pending(rgb_t c){
  if(Pend >= 0) Frame[Pend] = Blink(PendT, CONFIRM_PERIOD) ? c : OFF;
}

static void Render(void){
  int i;
  for(i = 0; i < 64; i++) Frame[i] = OFF;

  switch(State){
    case S_BOOT: {                           // rainbow sweep across the columns
      uint32_t t = Since(StateT);
      for(i = 0; i < 64; i++){
        int col = i % 8, k = (int)(t / 100) - col;
        if(k >= 0 && k < 8) Frame[i] = Scale(PALETTE[(col + (int)(t / 200)) % 9], 120);
      }
      break;
    }
    case S_CLEAR:
      for(i = 0; i < 64; i++) if(Present & BIT(i)) Frame[i] = Blink(StateT, BLINK_PERIOD) ? WHITE : OFF;
      break;

    case S_MODE:
      Draw_Small(1, 0, Scale(WHITE, 90));
      Draw_Small(2, 5, Scale(WHITE, 90));
      Frame[MODE_CELL_AI] = Scale(GREEN, WAIT_LEVEL);
      Frame[MODE_CELL_2P] = Scale(GREEN, WAIT_LEVEL);
      Draw_Pending(GREEN);
      break;

    case S_SHOW_PLAYER:
      Draw_Big(Picker, Scale(WHITE, 110));
      break;

    case S_COLOR:
    {
      bb_t ok = Color_Choices();
      for(i = 0; i < 64; i++) if(ok & BIT(i)) Frame[i] = Scale(Hue_RGB(Cell_Hue(i)), 110);
      if(Pend >= 0) Draw_Pending(Hue_RGB(Cell_Hue(Pend)));
    }
      break;

    case S_SETUP:
      for(i = 0; i < 64; i++){
        if(!(CENTER_CELLS & BIT(i))) continue;
        rgb_t c = (Disc[1] & BIT(i)) ? PColor[1] : PColor[2];
        Frame[i] = (Placed & BIT(i)) ? c : Scale(c, WAIT_LEVEL);
        if(SetupWait & BIT(i)) Frame[i] = Blink(SetupT[i], CONFIRM_PERIOD) ? c : OFF;
      }
      break;

    case S_PLAY:
    case S_AI_THINK:
      Draw_Discs();
      if(State == S_PLAY && AiTarget >= 0){
        if(Pend == AiTarget) Draw_Pending(PColor[2]);
        else Frame[AiTarget] = Blink(StateT, 250) ? PColor[2] : OFF;   // fast blink: put the AI's piece here
      } else if(State == S_PLAY){
        bb_t m = Rules_Moves(Disc[Turn], Disc[3 - Turn]);
        for(i = 0; i < 64; i++) if(m & BIT(i)) Frame[i] = Scale(PColor[Turn], HINT_LEVEL);
        Draw_Pending(PColor[Turn]);
      }
      break;

    case S_FLIP: {
      int shown = (int)(Since(StateT) / FLIP_STEP_MS);   // flips already shown
      Draw_Discs();
      for(i = shown; i < FlipN; i++) Frame[FlipList[i]] = PColor[3 - FlipPlayer];   // not flipped yet
      break;
    }

    case S_PASS:
      Draw_Discs();
      if(Blink(StateT, BLINK_PERIOD))
        for(i = 0; i < 64; i++) if(BORDER_CELLS & BIT(i)) Frame[i] = PColor[PassPlayer];
      break;

    case S_OVER:
      if(Since(StateT) < OVER_BLINK_MS){
        int on = Blink(StateT, BLINK_PERIOD);
        for(i = 0; i < 64; i++){
          int owner = (Disc[1] & BIT(i)) ? 1 : (Disc[2] & BIT(i)) ? 2 : 0;
          if(!owner) continue;
          if((owner == Winner || Winner == 0) && !on) continue;
          Frame[i] = PColor[owner];
        }
      } else if(Winner){
        Draw_Big(Winner, PColor[Winner]);
      } else {
        Draw_Small(1, 0, PColor[1]);
        Draw_Small(2, 5, PColor[2]);
      }
      break;
  }

  if(State == S_MODE || State == S_COLOR || State == S_SETUP || State == S_PLAY || State == S_FLIP)
    Draw_Errors();
}

// ---------------- interface ----------------

void Game_Init(uint32_t (*now_ms)(void), void (*log)(const char *line)){
  Now = now_ms; Log = log;
  T = Now();
  SwWas = 0; SwHeld = 0;
  Start_Clear();
  Go(S_BOOT);
  Say("Othello board ready");
  Render();
}

void Game_Step(const uint8_t present[64], int sw1_down){
  int i;
  T = Now();
  Present = 0;
  for(i = 0; i < 64; i++) if(present[i]) Present |= BIT(i);

  // SW1: short press = "piece on a dead cell", hold = restart
  SwShort = 0;
  if(sw1_down && !SwWas){ SwT = T; SwHeld = 0; }
  if(sw1_down && !SwHeld && Since(SwT) >= RESTART_HOLD_MS){
    SwHeld = 1;
    Say("Restart button: back to mode select");
    Start_Clear();
  }
  if(!sw1_down && SwWas && !SwHeld) SwShort = 1;
  SwWas = sw1_down;

  switch(State){
    case S_BOOT:        if(Since(StateT) >= BOOT_MS) Start_Clear(); break;
    case S_CLEAR:       Step_Clear(); break;
    case S_MODE:        Step_Mode(); break;
    case S_SHOW_PLAYER: if(Since(StateT) >= DIGIT_MS) Go(S_COLOR); break;
    case S_COLOR:       Step_Color(); break;
    case S_SETUP:       Step_Setup(); break;
    case S_PLAY:        Step_Play(); break;
    case S_AI_THINK:
      if(Since(StateT) > 0) Step_AI();       // one frame of "thinking" is drawn first
      break;
    case S_FLIP:        Step_Flip(); break;
    case S_PASS:        Step_Pass(); break;
    case S_OVER:        Step_Over(); break;
  }
  Render();
}

void Game_Color(int cell, uint8_t *r, uint8_t *g, uint8_t *b){
  if(cell < 0 || cell > 63){ *r = *g = *b = 0; return; }
  *r = Frame[cell].r; *g = Frame[cell].g; *b = Frame[cell].b;
}

void Game_SetLevel(int level){
  if(level < AI_LEVEL_MIN) level = AI_LEVEL_MIN;
  if(level > AI_LEVEL_MAX) level = AI_LEVEL_MAX;
  Level = level;
}

int Game_GetLevel(void){ return Level; }

const char *Game_StateName(void){ return STATE_NAME[State]; }

int Game_InSetup(void){
  return State == S_SETUP;
}

uint64_t Game_WaitMask(void){
  if(State == S_SETUP) return CENTER_CELLS & ~Placed;
  if(State == S_PLAY){
    bb_t allowed = (AiTarget >= 0) ? BIT(AiTarget) : Rules_Moves(Disc[Turn], Disc[3 - Turn]);
    return allowed & ~Placed;
  }
  return 0;
}
