// TEST CODE: version 18 (Dec 14): working version on Dec 14 with noise thresholds, pulsed emitters and drift tracking.
// This file: main loop for this test.

// File name: main.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Paris Talebi, Alfredo Regla, Gerald Calero, Hector TODO-last-name
//
// Description:
// Othello board, game v3 (difficulty levels). On reset the board calibrates
// its sensors (LEDs blue, keep the board EMPTY and hands away), then runs the
// game. Each loop it scans the matrix, passes the detected pieces and SW1 to
// the game (othello_game.c), and shows every cell's color on its LED.
//
// Sensor scanning (GPIO.c), the LED driver (WS2812.c) and the clock (PLL.c)
// are unchanged. The hand filter below cleans up the detections before the
// game sees them; the game then waits CONFIRM_MS before a piece counts.
//
// SW1 (PF4): hold 1 s = restart to the mode screen. Short press = "I put a
// piece on a cell whose sensor does not detect" (DEAD_CELLS in othello_game.h).
//
// AI difficulty: GAME_AI_LEVEL in othello_game.h (1 Beginner ... 5 Expert).

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "PLL.h"
#include "GPIO.h"
#include "WS2812.h"
#include "othello_game.h"

// Serial port (UART0 on the LaunchPad's USB, 115200 8N1).
#define LOG_SERIAL      0                  // 1 = print game events (moves, AI depth and time)
#define REPORT          0                  // 1 = also send every cell's sensor values (slow: ~85 ms)
#define REPORT_EVERY    4                  // send D/S every this many scans

// Sensor test: 1 = LEDs stay off (the game still runs unseen), so the voltage
// viewer shows the sensors with no LED light on them. 0 = normal game.
#define LEDS_OFF_TEST   0

// LED brightness, 0..255. The game's colors are full scale; this scales them
// down so a full board does not draw too much current from the 4.0 V supply.
#define LED_BRIGHTNESS  80


// Which LED each grid position lights. Index = row * NUM_COLS + col.
// LEDs are numbered 0-63 and snake down the columns:
//   column 1 goes down (r1 = 0 ... r8 = 7), column 2 comes back up (r8 = 8 ... r1 = 15), and so on.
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


// ---------------- hand filter ----------------
// A hand reflects IR too, so the game only sees a new piece when
//   1. it stays on for HOLD_SCANS scans in a row (a passing hand is ignored), and
//   2. no more than HAND_CELLS new cells are waiting at the same time (a hand
//      covers several cells at once, a piece only one).
// A cell must also read empty for RELEASE_SCANS scans in a row before the game
// sees it as empty, so a one-scan flicker does not restart a confirm.
#define HOLD_SCANS     8                   // about 8 x 33 ms = 0.27 s; higher = steadier, slower
#define HAND_CELLS     2                   // more new cells than this at once = a hand
#define RELEASE_SCANS  3                   // about 0.1 s

static uint8_t Shown[NUM_SENSORS];         // hand-filtered fast detection
static uint8_t Seen[NUM_SENSORS];          // what the game sees: Shown, plus slow detection on waiting cells
static uint8_t HoldCount[NUM_SENSORS];     // scans in a row a new cell has been on
static uint8_t OffCount[NUM_SENSORS];      // scans in a row a shown cell has been off

static void Hand_Filter(void){
  int i, waiting = 0;
  for(i = 0; i < NUM_SENSORS; i++){
    if(!SensorState[i]){
      HoldCount[i] = 0;
      if(Shown[i] && ++OffCount[i] >= RELEASE_SCANS) Shown[i] = 0;
    } else {
      OffCount[i] = 0;
      if(!Shown[i]) waiting++;
    }
  }
  for(i = 0; i < NUM_SENSORS; i++){
    if(!SensorState[i] || Shown[i]) continue;
    if(waiting > (Game_InSetup() ? 4 : HAND_CELLS))  // the 4 starting pieces may go on together
      HoldCount[i] = 0;                    // more = a hand: start their wait over
    else if(++HoldCount[i] >= HOLD_SCANS)  Shown[i] = 1;
  }
}


// ---------------- millisecond clock from the cycle counter ----------------
// The 32-bit cycle counter wraps every 53 s at 80 MHz, so the time is added
// up in small steps. The game and the AI call this many times a second.
static uint32_t LastCyc, CycLeft, Ms;

static uint32_t Millis(void){
  uint32_t now = DWT_CYCCNT_R;
  CycLeft += now - LastCyc;
  LastCyc = now;
  Ms += CycLeft / (CPU_HZ / 1000);
  CycLeft %= (CPU_HZ / 1000);
  return Ms;
}


// ---------------- SW1 (PF4, LOW when pressed) ----------------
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


// ---------------- serial port ----------------
#if LOG_SERIAL || REPORT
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

static void UART0_Text(const char *s){
  while(*s) UART0_Char(*s++);
}
#endif

#if LOG_SERIAL
static void Log_Line(const char *line){
  UART0_Text(line);
  UART0_Char('\r'); UART0_Char('\n');
}
#endif

#if REPORT
__attribute__((noinline)) static void UART0_Int(int v){
  char buf[7];
  int n = 0;
  if(v < 0){ UART0_Char('-'); v = -v; }
  do{ buf[n++] = (char)('0' + v % 10); v /= 10; }while(v && n < 7);
  while(n) UART0_Char(buf[--n]);
}

// One line: a letter, then 64 numbers separated by spaces.
// noinline: -O2 otherwise copies this into every call (about 4 KB), past Keil's 32 KB limit
__attribute__((noinline)) static void UART0_Line(char tag, const int16_t *vals){
  int i;
  UART0_Char(tag);
  for(i = 0; i < NUM_SENSORS; i++){ UART0_Char(' '); UART0_Int(vals[i]); }
  UART0_Char('\r'); UART0_Char('\n');
}

__attribute__((noinline)) static void UART0_States(void){
  int i;
  UART0_Char('S'); UART0_Char(' ');
  for(i = 0; i < NUM_SENSORS; i++) UART0_Char(SensorState[i] ? '1' : '0');
  UART0_Char('\r'); UART0_Char('\n');
}
#endif


int main(void){
  int i;
#if REPORT
  int reportCount = 0, calCount = 0;
#endif

  PLL_Init();
  Matrix_Init();
  WS2812_Init();
  SW1_Init();
#if LOG_SERIAL || REPORT
  UART0_Init();
#endif

  // Startup: LEDs blue as a "hands off" signal, then every cell's empty value
  // is recorded with the LEDs OFF (the brightest-lit sensors also see the LEDs,
  // so calibrating under blue made them read 40-70 mV high afterwards).
  // Keep the board EMPTY and hands away while blue and the moment after.
  for(i = 0; i < NUM_LEDS; i++) WS2812_SetColor(i, 0, 0, 40);
  WS2812_Show();
  Delay_us(400000);                    // 400 ms to let everything settle
  WS2812_AllOff();
  WS2812_Show();
  Delay_us(50000);
  Matrix_Calibrate();                  // about 1 s, LEDs off

  LastCyc = DWT_CYCCNT_R;
#if LOG_SERIAL
  Game_Init(Millis, Log_Line);
#else
  Game_Init(Millis, 0);
#endif

  while(1){
    Matrix_Scan();                     // about 32 ms for all 8 rows
    Hand_Filter();
    {                                  // weak cells: the slow average counts too, but only
      uint64_t wait = Game_WaitMask(); //   where the game is waiting for a piece
      for(i = 0; i < NUM_SENSORS; i++)
        Seen[i] = (uint8_t)(Shown[i] || (USE_SLOW_DETECT && SlowState[i] && ((wait >> i) & 1)));
    }
    Game_Step(Seen, SW1_Pressed());

#if !LEDS_OFF_TEST
    for(i = 0; i < NUM_SENSORS; i++){
      uint8_t r, g, b;
      if(SensorToLED[i] < 0) continue;
      Game_Color(i, &r, &g, &b);
      WS2812_SetColor(SensorToLED[i],
                      (uint8_t)(r * LED_BRIGHTNESS / 255),
                      (uint8_t)(g * LED_BRIGHTNESS / 255),
                      (uint8_t)(b * LED_BRIGHTNESS / 255));
    }
    WS2812_Show();
#endif

#if REPORT
    if(++reportCount >= REPORT_EVERY){
      reportCount = 0;
      if(calCount == 0){               // resend empty values and thresholds now and then
        UART0_Line('E', CellEmptyMV);
        UART0_Line('T', CellOnRiseMV);
        UART0_Line('N', CellNoiseMV);
        UART0_Line('U', CellSlowOnMV);
      }
      if(++calCount >= 10) calCount = 0;
      UART0_Line('D', CellDropMV);
      UART0_Line('L', CellSlowMV);
      UART0_States();
    }
#endif

    Delay_us(1000);                    // 1 ms between scans
  }
}
