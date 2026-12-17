// TEST CODE: version 12 (Dec 10): faster scan with self-calibration and slow drift tracking.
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
#include "tm4c123gh6pm.h"
#include "PLL.h"
#include "GPIO.h"
#include "WS2812.h"

// Live readings over the LaunchPad's USB serial port (UART0, PA0/PA1, 115200 8N1).
// 1 = send the cell values to the PC, 0 = off.
//   E ... = each cell's empty value (mV), 64 numbers, r1c1..r1c8, r2c1 ... r8c8
//   T ... = each cell's ON threshold (rise needed, mV)
//   P ... = each cell's measured rise with a piece (mV, 0 = not measured)
//   D ... = each cell's live signal (mV)
//   S ... = which cells are on (64 digits, 1 = on)
#define REPORT          1
#define REPORT_EVERY    16                 // send D/S every this many scans (about 4 per second)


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


// SW1 on the LaunchPad (PF4, LOW when pressed) starts a piece calibration.
static void SW1_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x20;                       // activate port F
  while((SYSCTL_PRGPIO_R & 0x20) == 0){};
  GPIO_PORTF_DIR_R   &= ~0x10;                     // PF4 input
  GPIO_PORTF_AFSEL_R &= ~0x10;
  GPIO_PORTF_AMSEL_R &= ~0x10;
  GPIO_PORTF_PCTL_R  &= ~0x000F0000;
  GPIO_PORTF_PUR_R   |=  0x10;                     // internal pull-up (switch goes to GND)
  GPIO_PORTF_DEN_R   |=  0x10;
}

static int SW1_Pressed(void){
  return (GPIO_PORTF_DATA_R & 0x10) == 0;
}

static void All_LEDs(uint8_t r, uint8_t g, uint8_t b){
  int i;
  for(i = 0; i < NUM_LEDS; i++) WS2812_SetColor(i, r, g, b);
  WS2812_Show();
}

// Piece calibration: LEDs green while measuring, then 2 green flashes if it
// worked or 2 red flashes if no cell had a piece on it.
static void Piece_Calibration(void){
  int i, count;
  All_LEDs(0, 40, 0);                              // green: keep pieces still, hands away
  Delay_us(500000);                                // time to take your hand off SW1
  count = Matrix_CalibratePieces();
  for(i = 0; i < 2; i++){
    All_LEDs(0, 0, 0);
    Delay_us(200000);
    if(count > 0) All_LEDs(0, 60, 0);
    else          All_LEDs(60, 0, 0);
    Delay_us(200000);
  }
  All_LEDs(0, 0, 0);
  while(SW1_Pressed()){};                          // wait for release
}


#if REPORT
static void UART0_Init(void){
  SYSCTL_RCGCUART_R |= 0x01;                       // activate UART0
  SYSCTL_RCGCGPIO_R |= 0x01;                       // activate port A
  while((SYSCTL_PRUART_R & 0x01) == 0){};
  while((SYSCTL_PRGPIO_R & 0x01) == 0){};
  UART0_CTL_R  &= ~0x01;                           // disable while configuring
  UART0_IBRD_R  = 43;                              // 80 MHz / (16 x 115200) = 43.403
  UART0_FBRD_R  = 26;                              // 0.403 x 64 = 26
  UART0_LCRH_R  = 0x70;                            // 8 bits, no parity, 1 stop, FIFOs on
  UART0_CC_R    = 0;                               // system clock
  UART0_CTL_R  |= 0x301;                           // enable RX, TX, UART
  GPIO_PORTA_AFSEL_R |= 0x03;                      // PA0, PA1 = UART0 (PA2 LED untouched)
  GPIO_PORTA_PCTL_R   = (GPIO_PORTA_PCTL_R & ~0x000000FF) | 0x00000011;
  GPIO_PORTA_AMSEL_R &= ~0x03;
  GPIO_PORTA_DEN_R   |= 0x03;
}

static void UART0_Char(char c){
  while(UART0_FR_R & 0x20){};                      // wait while the TX FIFO is full
  UART0_DR_R = (uint32_t)c;
}

static void UART0_Int(int v){
  char buf[7];
  int n = 0;
  if(v < 0){ UART0_Char('-'); v = -v; }
  do{ buf[n++] = (char)('0' + v % 10); v /= 10; }while(v && n < 7);
  while(n) UART0_Char(buf[--n]);
}

// Send one line: a letter, then 64 numbers separated by spaces.
static void UART0_Line(char tag, const int16_t *vals){
  int i;
  UART0_Char(tag);
  for(i = 0; i < NUM_SENSORS; i++){ UART0_Char(' '); UART0_Int(vals[i]); }
  UART0_Char('\r'); UART0_Char('\n');
}

static void UART0_States(void){
  int i;
  UART0_Char('S'); UART0_Char(' ');
  for(i = 0; i < NUM_SENSORS; i++) UART0_Char(SensorState[i] ? '1' : '0');
  UART0_Char('\r'); UART0_Char('\n');
}
#endif


int main(void){
  int i;
#if REPORT
  int reportCount = 0;
#endif

  PLL_Init();
  Matrix_Init();
  WS2812_Init();
  SW1_Init();
#if REPORT
  UART0_Init();
#endif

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

    if(SW1_Pressed()){                 // piece calibration
      Piece_Calibration();
      for(i = 0; i < NUM_SENSORS; i++) Shown[i] = 2;   // force the LEDs to redraw
    }

    Matrix_Scan();                     // about 12 ms for all 8 rows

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

#if REPORT
    if(++reportCount >= REPORT_EVERY){
      static int calCount = 0;
      reportCount = 0;
      if(calCount == 0){                             // resend empty values and thresholds now and then
        UART0_Line('E', CellEmptyMV);
        UART0_Line('T', CellOnRiseMV);
        UART0_Line('P', PieceRiseMV);
      }
      if(++calCount >= 10) calCount = 0;
      UART0_Line('D', CellDropMV);
      UART0_States();
    }
#endif

    Delay_us(3000);                    // 3 ms between scans
  }
}
