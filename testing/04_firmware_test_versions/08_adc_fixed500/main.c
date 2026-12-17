// TEST CODE: version 8 (Dec 10): per-cell calibration: ON at 50% of each cell's rise, OFF at 30%, min 100 mV.
// This file: main loop for this test.

// File name: main.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// repeatedly scans the matrix and lights one LED for each cell that reports a detection.
// The mapping from a grid position to an LED index lives here so the scanning
// module stays independent of how the results are displayed.

#include <stdint.h>
#include "PLL.h"
#include "GPIO.h"
#include "WS2812.h"


// Which LED each grid position lights. Index = row * NUM_COLS + col.
// LEDs are numbered 0-63 and snake down the columns:
//   column 1 goes down (r1 = 0 ... r8 = 7), column 2 comes back up (r8 = 8 ... r1 = 15), and so on.
// Use -1 for a grid position that has no sensor wired into it.
//         c1  c2  c3  c4  c5  c6  c7  c8
static const int SensorToLED[NUM_SENSORS] = {
  /*r1*/    0, 15, 16, 31, 32, 47, 48, 63,
  /*r2*/    1, 14, 17, 30, 33, 46, 49, 62,
  /*r3*/    2, 13, 18, 29, 34, 45, 50, 61,
  /*r4*/    3, 12, 19, 28, 35, 44, 51, 60,
  /*r5*/    4, 11, 20, 27, 36, 43, 52, 59,
  /*r6*/    5, 10, 21, 26, 37, 42, 53, 58,
  /*r7*/    6,  9, 22, 25, 38, 41, 54, 57,
  /*r8*/    7,  8, 23, 24, 39, 40, 55, 56};

//rgb color code
// Kept dim on purpose. At 128,0,128 a full board draws over 1 A, and that
// current through the shared ground can shift the column levels.
#define DETECT_RED     100
#define DETECT_GREEN   0
#define DETECT_BLUE    100

// What the LEDs are currently showing for each cell.
static uint8_t Shown[NUM_SENSORS];


int main(void){
  int i;

  PLL_Init();
  Matrix_Init();
  WS2812_Init();

  // Startup: LEDs blue while every cell's empty value is recorded.
  // Keep the board EMPTY and hands away while the board is blue.
  for(i = 0; i < NUM_LEDS; i++){
    WS2812_SetColor(i, 0, 0, 40);      // blue
  }
  WS2812_Show();
  Delay_us(400000);                    // 400 ms to let everything settle
  Matrix_Calibrate();                  // about 0.5 s
  WS2812_AllOff();
  WS2812_Show();

  while(1){
    int changed = 0;
    Matrix_Scan();                     // about 32 ms for all 8 rows

    // Only send the strip when a cell changed, so the LEDs are not
  
    for(i = 0; i < NUM_SENSORS; i++){
      if(SensorState[i] != Shown[i]){ Shown[i] = SensorState[i]; changed = 1; }
    }

    if(changed){
      for(i = 0; i < NUM_SENSORS; i++){
        if(SensorToLED[i] < 0) continue;             // no sensor at this position
        if(Shown[i]){
          WS2812_SetColor(SensorToLED[i], DETECT_RED, DETECT_GREEN, DETECT_BLUE);
        } else {
          WS2812_SetColor(SensorToLED[i], 0, 0, 0);
        }
      }
      WS2812_Show();
    }

    Delay_us(20000);                   // 20 ms between scans
  }
}
