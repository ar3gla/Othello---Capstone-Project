// TEST CODE: version 2 (Dec 6): first calibration try: board reads itself empty at reset, a cell counts at 85% of its change.
// This file: sensor matrix code (rows, columns, reading the sensors).

// File name: GPIO.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Sets up the row outputs and column inputs of the IR sensor matrix and scans it.
// PB0-PB5, PE2 and PE3 drive the row MOSFET gates. The columns are on PD0-PD3,
// PD6, PD7, PF0 and PE1. Each column has an external 100k pull-up to 3.3V and
// the chip's internal pull-up (about 20k), so together they pull up with about
// 17k. Because the columns never go above 3.3V, the pins are within their
// ratings in both digital and analog mode.
//
// Instead of reading every column at one fixed time, the scan times how long
// each column takes to fall LOW after its row turns on. A stronger reflection
// pulls the column down faster. No two sensors are alike, so at power-up the
// board (which must be empty) is scanned CAL_SCANS times and the fastest fall
// time of every cell is stored as that cell's empty baseline. During play a
// cell counts as a piece when it falls in less than DETECT_PERCENT of its own
// baseline. Weak and strong sensors each get their own threshold.
//
// Before each row, every row is turned off for GAP_US and the columns are read.
// A column that is already LOW then (room light, or a slow sensor from the
// previous row) is ignored for that row. A row's result is only accepted after
// two scans in a row agree.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "PLL.h"
#include "GPIO.h"


#define ROW_PINS_B  0x3F                   // PB0-PB5 = r1-r6
#define ROW_PINS_E  0x0C                   // PE2, PE3 = r7, r8
#define COL_PINS_D  0xCF                   // PD0-PD3, PD6, PD7 = c1-c6
#define COL_PINS_F  0x01                   // PF0 = c7
#define COL_PINS_E  0x02                   // PE1 = c8
#define SW1_PIN     0x10                   // PF4 = onboard SW1

// Row enable bit for each row, and which port it is on (0 = Port B, 1 = Port E).
static const uint32_t RowMask[NUM_ROWS] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x04, 0x08};
static const uint8_t  RowOnE[NUM_ROWS]  = {0, 0, 0, 0, 0, 0, 1, 1};

// Detection results from the most recent scan.
uint8_t SensorState[NUM_SENSORS];

// Debounce: a row's result is only accepted after two scans in a row agree.
static uint8_t LastDet[NUM_ROWS];

// Calibration: each cell's fastest fall time with the board empty, and the
// fall time it has to beat to count as a piece (both in microseconds).
static uint16_t Baseline[NUM_SENSORS];
static uint16_t Threshold[NUM_SENSORS];


static void Rows_Off(void){
  GPIO_PORTB_DATA_R &= ~ROW_PINS_B;
  GPIO_PORTE_DATA_R &= ~ROW_PINS_E;
}

static void Row_On(int row){
  Rows_Off();
  if(RowOnE[row]) GPIO_PORTE_DATA_R |= RowMask[row];
  else            GPIO_PORTB_DATA_R |= RowMask[row];
}

// Read all eight columns. Bit c = 1 when column c is LOW (sensor conducting).
static uint8_t Columns_ReadLow(void){
  uint32_t d = GPIO_PORTD_DATA_R;
  uint32_t f = GPIO_PORTF_DATA_R;
  uint32_t e = GPIO_PORTE_DATA_R;
  uint8_t high = (uint8_t)((d & 0x0F)                  // c1-c4 = PD0-PD3
                         | (((d >> 6) & 1) << 4)       // c5 = PD6
                         | (((d >> 7) & 1) << 5)       // c6 = PD7
                         | ((f & 1) << 6)              // c7 = PF0
                         | (((e >> 1) & 1) << 7));     // c8 = PE1
  return (uint8_t)~high;
}

// Turn one row on and time how long each column takes to fall LOW.
// fall[col] = microseconds until the column went LOW, or SCAN_MAX_US if it
// never did, or if it was already LOW with every row off.
static void Row_Time(int row, uint16_t fall[NUM_COLS]){
  uint8_t offLow, low, newly, fallen;
  uint32_t start, t;
  const uint32_t maxCycles = SCAN_MAX_US * CYCLES_PER_US;
  int col;

  for(col = 0; col < NUM_COLS; col++) fall[col] = SCAN_MAX_US;

  Rows_Off();                                      // gap: every emitter off
  Delay_us(GAP_US);
  offLow = Columns_ReadLow();                      // columns already LOW with nothing lit
  fallen = offLow;                                 // ignore those for this row

  Row_On(row);
  start = DWT_CYCCNT_R;
  do{
    low = Columns_ReadLow();
    t = DWT_CYCCNT_R - start;
    newly = (uint8_t)(low & ~fallen);              // columns that just went LOW
    if(newly){
      for(col = 0; col < NUM_COLS; col++){
        if((newly >> col) & 1) fall[col] = (uint16_t)(t / CYCLES_PER_US);
      }
      fallen |= newly;
    }
  } while(fallen != 0xFF && t < maxCycles);        // stop when every column fell or time is up

  Rows_Off();
}


// Set up the row outputs, the column inputs and SW1.
void Matrix_Init(void){
  int i;

  SYSCTL_RCGCGPIO_R |= 0x3A;                       // activate ports B, D, E, F
  while((SYSCTL_PRGPIO_R & 0x3A) != 0x3A){};

  // PB0-PB5: row outputs. Pull-downs keep the MOSFETs off at reset.
  // PB6/PB7 are left alone because they are tied to PD0/PD1.
  GPIO_PORTB_AMSEL_R &= ~ROW_PINS_B;               // disable analog
  GPIO_PORTB_PCTL_R  &= ~0x00FFFFFF;               // regular GPIO function
  GPIO_PORTB_AFSEL_R &= ~ROW_PINS_B;               // no alternate function
  GPIO_PORTB_PDR_R   |=  ROW_PINS_B;               // internal pull-down
  GPIO_PORTB_DIR_R   |=  ROW_PINS_B;               // outputs
  GPIO_PORTB_DR8R_R  |=  ROW_PINS_B;               // 8 mA drive for faster gate switching
  GPIO_PORTB_DEN_R   |=  ROW_PINS_B;               // enable digital I/O

  // PE2, PE3: row outputs.
  GPIO_PORTE_AMSEL_R &= ~ROW_PINS_E;
  GPIO_PORTE_PCTL_R  &= ~0x0000FF00;
  GPIO_PORTE_AFSEL_R &= ~ROW_PINS_E;
  GPIO_PORTE_PDR_R   |=  ROW_PINS_E;
  GPIO_PORTE_DIR_R   |=  ROW_PINS_E;
  GPIO_PORTE_DR8R_R  |=  ROW_PINS_E;
  GPIO_PORTE_DEN_R   |=  ROW_PINS_E;

  // PD0-PD3, PD6, PD7: column inputs. PD7 is locked at reset.
  GPIO_PORTD_LOCK_R   = GPIO_LOCK_KEY;
  GPIO_PORTD_CR_R    |= 0x80;
  GPIO_PORTD_AMSEL_R &= ~COL_PINS_D;
  GPIO_PORTD_PCTL_R  &= ~0xFF00FFFF;
  GPIO_PORTD_AFSEL_R &= ~COL_PINS_D;
  GPIO_PORTD_DIR_R   &= ~COL_PINS_D;               // inputs
  GPIO_PORTD_PUR_R   |=  COL_PINS_D;               // internal pull-up on, alongside the external 100k to 3.3V (does not work with it off)
  GPIO_PORTD_DEN_R   |=  COL_PINS_D;

  // PF0: column input. PF0 is locked at reset.
  // PF4: SW1 input (pressed = LOW).
  GPIO_PORTF_LOCK_R   = GPIO_LOCK_KEY;
  GPIO_PORTF_CR_R    |= 0x01;
  GPIO_PORTF_AMSEL_R &= ~(COL_PINS_F | SW1_PIN);
  GPIO_PORTF_PCTL_R  &= ~0x000F000F;
  GPIO_PORTF_AFSEL_R &= ~(COL_PINS_F | SW1_PIN);
  GPIO_PORTF_DIR_R   &= ~(COL_PINS_F | SW1_PIN);
  GPIO_PORTF_PUR_R   |=  (COL_PINS_F | SW1_PIN);   // internal pull-ups on (column c7 and SW1)
  GPIO_PORTF_DEN_R   |=  (COL_PINS_F | SW1_PIN);

  // PE1: column input.
  GPIO_PORTE_AMSEL_R &= ~COL_PINS_E;
  GPIO_PORTE_PCTL_R  &= ~0x000000F0;
  GPIO_PORTE_AFSEL_R &= ~COL_PINS_E;
  GPIO_PORTE_DIR_R   &= ~COL_PINS_E;
  GPIO_PORTE_PUR_R   |=  COL_PINS_E;               // internal pull-up on
  GPIO_PORTE_DEN_R   |=  COL_PINS_E;

  Rows_Off();                                      // all rows off to start

  // Until calibration runs, nothing counts as a piece.
  for(i = 0; i < NUM_SENSORS; i++){ Baseline[i] = SCAN_MAX_US; Threshold[i] = 0; }
}


// Learn every cell's empty-board fall time. The board must be EMPTY.
// The fastest time seen over CAL_SCANS scans is kept, so the threshold is set
// against the strongest reflection that cell ever gives with no piece on it.
void Matrix_Calibrate(void){
  uint16_t fall[NUM_COLS];
  int i, n, row, col;

  for(i = 0; i < NUM_SENSORS; i++) Baseline[i] = SCAN_MAX_US;

  for(n = 0; n < CAL_SCANS; n++){
    for(row = 0; row < NUM_ROWS; row++){
      Row_Time(row, fall);
      for(col = 0; col < NUM_COLS; col++){
        i = row * NUM_COLS + col;
        if(fall[col] < Baseline[i]) Baseline[i] = fall[col];
      }
    }
    Delay_us(5000);
  }

  for(i = 0; i < NUM_SENSORS; i++){
    Threshold[i] = (uint16_t)(((uint32_t)Baseline[i] * DETECT_PERCENT) / 100);
    SensorState[i] = 0;
  }
  for(row = 0; row < NUM_ROWS; row++) LastDet[row] = 0;
}


// Time every row and mark the cells that fell faster than their threshold.
void Matrix_Scan(void){
  uint16_t fall[NUM_COLS];
  uint8_t det;
  int row, col;

  for(row = 0; row < NUM_ROWS; row++){
    Row_Time(row, fall);

    det = 0;
    for(col = 0; col < NUM_COLS; col++){
      if(fall[col] < Threshold[row * NUM_COLS + col]) det |= (uint8_t)(1 << col);
    }

    if(det != LastDet[row]){                       // changed since last scan: wait for a second look
      LastDet[row] = det;
      continue;
    }
    for(col = 0; col < NUM_COLS; col++){
      SensorState[row * NUM_COLS + col] = (det >> col) & 1;
    }
  }
}


// 1 while SW1 (PF4) is held down.
int SW1_Pressed(void){
  return (GPIO_PORTF_DATA_R & SW1_PIN) == 0;
}
