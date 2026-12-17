// TEST CODE: my first LED + IR sensor test, started on a 2x2 grid and grown to 4x4. Covering a sensor turns its LED off.
// This file: main loop for this test.

// File name: main.c
// Course number: CECS 490B
// Term: Spring 2026
// Project number: Othello
// Project description: 4x4 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo REegla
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
// Use -1 for a grid position that has no sensor wired into it.
//   0 = r0c0   1 = r0c1   2 = r0c2   3 = r0c3
//   4 = r1c0   5 = r1c1   6 = r1c2   7 = r1c3
//	 8 = r2c0   9 = r2c1  10 = r2c2  11 = r2c0 
static const int SensorToLED[NUM_SENSORS] = { 0,  1,  2,  3,
                                              4,  5,  6,  7,
                                              8,  9, 10, 11,
                                             12, 13, 14, 15};
//rgb color code
#define DETECT_RED     128
#define DETECT_GREEN   0
#define DETECT_BLUE    128


int main(void){
  int i;

  PLL_Init();
  PortE_Init();
  PortB_Init();
  WS2812_Init();

  // Startup flash just to test led
  for(i = 0; i < NUM_LEDS; i++){
    WS2812_SetColor(i, 0, 0, 40);      // blue
  }
  WS2812_Show();
  Delay_us(400000);                    // about 400 ms
  WS2812_AllOff();
  WS2812_Show();

  while(1){
    Matrix_Scan();

    for(i = 0; i < NUM_SENSORS; i++){
      if(SensorToLED[i] < 0) continue;               // no sensor at this position
      if(SensorState[i]){
        WS2812_SetColor(SensorToLED[i], DETECT_RED, DETECT_GREEN, DETECT_BLUE);
      } else {
        WS2812_SetColor(SensorToLED[i], 0, 0, 0);
      }
    }

    WS2812_Show();
    Delay_us(20000);                   // about 20 ms between scans
  }
}