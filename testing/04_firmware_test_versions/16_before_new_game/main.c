// TEST CODE: version 16 (Dec 11): saved before switching to the new game code (game, AI and rules files).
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
// Othello, human vs AI. On reset the board calibrates its sensors (LEDs blue,
// keep the board empty), then starts a new game. Each loop it scans the
// matrix, filters out hands, passes the detected pieces to the game, and
// shows every cell's color on its LED. The mapping from a grid position to an
// LED index lives here so the scanning module stays independent of the display.
// SW1 accepts the AI's move without a piece (for a cell whose sensor does not
// detect).

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "PLL.h"
#include "GPIO.h"
#include "WS2812.h"
#include "Othello.h"

// Live readings over the LaunchPad's USB serial port (UART0, PA0/PA1, 115200 8N1).
// 1 = send the cell values to the PC, 0 = off.
//   E ... = each cell's empty value (mV), 64 numbers, r1c1..r1c8, r2c1 ... r8c8
//   T ... = each cell's ON threshold (rise needed, mV)
//   D ... = each cell's live signal (mV)
//   S ... = which cells are on (64 digits, 1 = on)
#define REPORT          0                  // off for speed: sending takes up to ~85 ms
#define REPORT_EVERY    8                  // send D/S every this many scans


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

// Hand filter: a hand reflects IR too, so a new detection is only shown when
//   1. it stays on for HOLD_SCANS scans in a row (a passing hand is ignored), and
//   2. no more than HAND_CELLS new cells are waiting at the same time (a hand
//      covers several cells at once, a piece only one).
// A cell that goes off turns its LED off right away.
#define HOLD_SCANS     8                   // about 8 x 33 ms = 0.27 s; higher = steadier, slower
#define HAND_CELLS     2                   // more new cells than this at once = a hand

// What the LEDs are currently showing for each cell.
static uint8_t Shown[NUM_SENSORS];

// How many scans in a row each new cell has been on.
static uint8_t HoldCount[NUM_SENSORS];


// SW1 on the LaunchPad (PF4, LOW when pressed).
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
  uint32_t tick = 0;
  int swWas = 0;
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

  Othello_Init();                      // new game every reset

  while(1){
    int changed = 0, waiting = 0, sw, confirm;
    Matrix_Scan();                     // about 32 ms for all 8 rows

    // Cells that went off: LED off right away. New cells: count how many are waiting.
    for(i = 0; i < NUM_SENSORS; i++){
      if(!SensorState[i]){
        HoldCount[i] = 0;
        if(Shown[i]){ Shown[i] = 0; changed = 1; }
      } else if(!Shown[i]){
        waiting++;
      }
    }

    // Hand filter: too many new cells at once is a hand, so start their wait over.
    // Otherwise a new cell is shown once it has stayed on for HOLD_SCANS scans.
    for(i = 0; i < NUM_SENSORS; i++){
      if(!SensorState[i] || Shown[i]) continue;
      if(waiting > HAND_CELLS){
        HoldCount[i] = 0;
      } else if(++HoldCount[i] >= HOLD_SCANS){
        Shown[i] = 1;
        changed = 1;
      }
    }

    (void)changed;

    // SW1: one confirm per press.
    sw = SW1_Pressed();
    confirm = (sw && !swWas);
    swWas = sw;

    // Game step with the hand-filtered pieces, then draw every cell's color.
    Othello_Step(Shown, confirm, tick);
    for(i = 0; i < NUM_SENSORS; i++){
      uint8_t r, g, b;
      if(SensorToLED[i] < 0) continue;             // no LED at this position
      Othello_Color(i, &r, &g, &b);
      WS2812_SetColor(SensorToLED[i], r, g, b);
    }
    WS2812_Show();
    tick++;

#if REPORT
    if(++reportCount >= REPORT_EVERY){
      static int calCount = 0;
      reportCount = 0;
      if(calCount == 0){                             // resend empty values and thresholds now and then
        UART0_Line('E', CellEmptyMV);
        UART0_Line('T', CellOnRiseMV);
      }
      if(++calCount >= 10) calCount = 0;
      UART0_Line('D', CellDropMV);
      UART0_States();
    }
#endif

    Delay_us(1000);                    // 1 ms between scans (each row still gets its full GAP_US)
  }
}
