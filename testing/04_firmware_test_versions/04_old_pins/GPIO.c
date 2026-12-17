// TEST CODE: version 4 (Dec 9): last version on the old column pins, before moving to ADC pins.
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
// Configures the general purpose I/O used by the infrared sensor matrix and
// implements the row scanning routine. PB0-PB5, PE2 and PE3 drive the gates
// of the row MOSFETs that switch each row of infrared emitters. The column
// lines are on PD0-PD3, PD6, PD7, PF0 and PE1, and each is held high by an
// external pull-up resistor. Because eight sensors share one column line, the
// scan energizes a single row at a time so a low reading can only have come
// from the cell in the row that is currently lit.
//
// Before each row, every row is turned off for a short gap and the columns
// are read. A column only counts as a detection if it is LOW with the row on
// and was not already LOW in the gap. This stops a slow sensor from the
// previous row showing up in the next row. A row's result is only accepted
// after two scans in a row agree.
//
// The column pins also use the chip's internal pull-up, the same as the v10
// tester. With the wood cover this keeps empty cells from reading as detected.
// The external 10k pull-ups go to 5V, so a small current (about 0.5 mA in total)
// flows into the chip's 3.3V rail.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "PLL.h"
#include "GPIO.h"


#define ROW_PINS_B  0x3F                   // PB0-PB5 = r1-r6
#define ROW_PINS_E  0x0C                   // PE2, PE3 = r7, r8
#define COL_PINS_D  0xCF                   // PD0-PD3, PD6, PD7 = c1-c6
#define COL_PINS_F  0x01                   // PF0 = c7
#define COL_PINS_E  0x02                   // PE1 = c8

// Row enable bit for each row, and which port it is on (0 = Port B, 1 = Port E).
static const uint32_t RowMask[NUM_ROWS] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x04, 0x08};
static const uint8_t  RowOnE[NUM_ROWS]  = {0, 0, 0, 0, 0, 0, 1, 1};

// Detection results from the most recent scan.
uint8_t SensorState[NUM_SENSORS];

// Debounce: a row's result is only accepted after two scans in a row agree.
static uint8_t LastDet[NUM_ROWS];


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


// Set up the row outputs and column inputs.
void Matrix_Init(void){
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
  GPIO_PORTD_PUR_R   |=  COL_PINS_D;               // internal pull-up on, same as the v10 tester
  GPIO_PORTD_DEN_R   |=  COL_PINS_D;

  // PF0: column input. PF0 is locked at reset.
  GPIO_PORTF_LOCK_R   = GPIO_LOCK_KEY;
  GPIO_PORTF_CR_R    |= 0x01;
  GPIO_PORTF_AMSEL_R &= ~COL_PINS_F;
  GPIO_PORTF_PCTL_R  &= ~0x0000000F;
  GPIO_PORTF_AFSEL_R &= ~COL_PINS_F;
  GPIO_PORTF_DIR_R   &= ~COL_PINS_F;
  GPIO_PORTF_PUR_R   |=  COL_PINS_F;
  GPIO_PORTF_DEN_R   |=  COL_PINS_F;

  // PE1: column input.
  GPIO_PORTE_AMSEL_R &= ~COL_PINS_E;
  GPIO_PORTE_PCTL_R  &= ~0x000000F0;
  GPIO_PORTE_AFSEL_R &= ~COL_PINS_E;
  GPIO_PORTE_DIR_R   &= ~COL_PINS_E;
  GPIO_PORTE_PUR_R   |=  COL_PINS_E;
  GPIO_PORTE_DEN_R   |=  COL_PINS_E;

  Rows_Off();                                      // all rows off to start
}


// Light one row of emitters at a time and read every column during that row.
// A column reads LOW when its phototransistor sees the lit emitter.
void Matrix_Scan(void){
  uint8_t offLow, onLow, det;
  int row, col;

  for(row = 0; row < NUM_ROWS; row++){
    Rows_Off();                                    // gap: every emitter off
    Delay_us(GAP_US);
    offLow = Columns_ReadLow();                    // columns already LOW with nothing lit

    Row_On(row);                                   // this row on
    Delay_us(SETTLE_US);                           // let emitter and sensor settle
    onLow = Columns_ReadLow();

    det = (uint8_t)(onLow & ~offLow);              // only columns this row pulled LOW
    if(det != LastDet[row]){                       // changed since last scan: wait for a second look
      LastDet[row] = det;
      continue;
    }
    for(col = 0; col < NUM_COLS; col++){
      SensorState[row * NUM_COLS + col] = (det >> col) & 1;
    }
  }

  Rows_Off();                                      // leave all rows off
}
