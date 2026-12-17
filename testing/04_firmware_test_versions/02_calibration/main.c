// TEST CODE: version 2 (Dec 6): first calibration try: board reads itself empty at reset, a cell counts at 85% of its change.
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
#define DETECT_RED     100
#define DETECT_GREEN   0
#define DETECT_BLUE    30

// What the LEDs are currently showing for each cell.
static uint8_t Shown[NUM_SENSORS];


int main(void){
  int i;

  PLL_Init();
  Matrix_Init();
  WS2812_Init();

  // Startup flash just to test led
  for(i = 0; i < NUM_LEDS; i++){
    WS2812_SetColor(i, 0, 0, 40);      // blue
  }
  WS2812_Show();
  Delay_us(400000);                    // 400 ms
  WS2812_AllOff();
  WS2812_Show();

  // Learn every cell's empty-board reading. The board must be EMPTY at power-up.
  Matrix_Calibrate();

  while(1){
    int changed = 0;

    // SW1: calibrate again (clear the board first). The board flashes green.
    if(SW1_Pressed()){
      for(i = 0; i < NUM_LEDS; i++) WS2812_SetColor(i, 0, 40, 0);   // green
      WS2812_Show();
      while(SW1_Pressed()){};          // wait for release
      Delay_us(300000);                // 300 ms to move your hand away
      WS2812_AllOff();
      WS2812_Show();
      Matrix_Calibrate();
      for(i = 0; i < NUM_SENSORS; i++) Shown[i] = 0;   // LEDs are all off now
    }

    Matrix_Scan();                     // up to about 6 ms for all 8 rows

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
