// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: step-by-step sensor scan.

// File name: Scan.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Scans the sensor matrix one step at a time without blocking. Each row takes
// two phases. In the even phase every row is off (the gap); the columns read
// then are the baseline. In the odd phase one row is on (the settle). A column
// counts as detected when it is LOW with the row on and was not LOW in the
// gap before it. Every reading is a majority vote of NUM_SAMPLES reads.
//
// Each cell then goes through a filter: its level goes up one on a scan that
// sees it and down one on a scan that does not (0..LevelMax). The cell turns
// on at LevelOn and off at LevelOff, so a weak sensor through the wood that
// misses now and then does not flicker. The green board LED toggles every 32
// full scans.

#include <stdint.h>
#include "Scan.h"
#include "GPIO.h"
#include "Timer.h"

#define NUM_SAMPLES    5        // reads per column reading, majority vote
#define SAMPLE_GAP_US  200      // time between those reads

uint8_t  NumRows = 2, NumCols = 2;
uint32_t SettleUs = 4000;
uint32_t GapUs    = 2000;
uint8_t  Manual = 0;
uint8_t  HeldRow = 0;
uint8_t  LevelOn = 5, LevelOff = 2, LevelMax = 8;

uint8_t  Grid[8];
uint8_t  Ambient;
uint8_t  RawOn[8], RawOff[8];

static uint8_t  Level[64];          // filter level per cell, index = row * 8 + col
static uint8_t  Phase = 0;          // even = all rows off, odd = row (Phase/2) on
static uint8_t  OffLow;             // columns LOW during the gap before the current row
static uint32_t PhaseStart;
static uint32_t ScanCount = 0;

// Columns LOW in more than half of NUM_SAMPLES reads
static uint8_t ReadVoted(void){
  uint8_t count[8] = {0};
  uint8_t v, result = 0;
  int s, c;
  for(s = 0; s < NUM_SAMPLES; s++){
    if(s) Delay_us(SAMPLE_GAP_US);
    v = Columns_ReadLow(NumCols);
    for(c = 0; c < 8; c++) if(v & (1 << c)) count[c]++;
  }
  for(c = 0; c < 8; c++) if(count[c] > NUM_SAMPLES / 2) result |= (uint8_t)(1 << c);
  return result;
}

void Scan_Step(void){
  uint32_t need;
  uint8_t v;
  if(Manual) return;
  need = (Phase & 1) ? US(SettleUs) : US(GapUs);
  if((DWT_CYCCNT_R - PhaseStart) < need) return;
  v = ReadVoted();
  if((Phase & 1) == 0){
    OffLow = v;                                   // reading with every IR LED off
    if((Phase >> 1) < 8) RawOff[Phase >> 1] = v;
    if(Phase == 0) Ambient = v;
  } else {
    uint8_t r = (uint8_t)(Phase >> 1);
    uint8_t det = (uint8_t)(v & ~OffLow);         // only columns that went LOW because THIS row lit up
    uint8_t c, g = Grid[r];
    RawOn[r] = v;
    for(c = 0; c < NumCols; c++){
      uint8_t *lv = &Level[r * 8 + c];
      if(det & (1 << c)){ if(*lv < LevelMax) (*lv)++; }
      else              { if(*lv > 0)        (*lv)--; }
      if(*lv >= LevelOn)  g |= (uint8_t)(1 << c);
      if(*lv <= LevelOff) g &= (uint8_t)~(1 << c);
    }
    Grid[r] = g;
  }
  Phase++;
  if(Phase >= (uint8_t)(2 * NumRows)){
    Phase = 0;
    ScanCount++;
    if((ScanCount & 31) == 0) BOARD_GREEN ^= 0x08;
  }
  if(Phase & 1) Row_On((uint8_t)(Phase >> 1)); else Rows_Off();
  PhaseStart = DWT_CYCCNT_R;
}

void Scan_Restart(void){
  uint8_t i;
  for(i = 0; i < 8; i++) Grid[i] = 0;
  for(i = 0; i < 64; i++) Level[i] = 0;
  Ambient = 0;
  OffLow = 0;
  Phase = 0;
  Rows_Off();
  PhaseStart = DWT_CYCCNT_R;
}
