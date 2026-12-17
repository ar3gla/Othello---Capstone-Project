// TEST CODE: version 6 (Dec 9): first ADC version: reads column voltages, fixed 2200 mV threshold.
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
// lines are on PD0-PD3, PE0, PE4, PE5 and PE1, and each is held high by an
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
// Voltage reference (USE_ADC = 1): every column pin is also an ADC input, so
// instead of the chip's fixed LOW level (about 1.15V) the scan compares each
// column voltage with THRESH_MV (2.2V by default). A cell counts when its
// column is below THRESH_MV with its row on and was above it with every row
// off. ADC0 sample sequencer 0 samples all eight columns in one go. This is
// only safe because the external 10k pull-ups go to 3.3V.
//
// Digital read (USE_ADC = 0): the column pins also use the chip's internal
// pull-up, the same as the v10 tester.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "PLL.h"
#include "GPIO.h"


#define ROW_PINS_B  0x3F                   // PB0-PB5 = r1-r6
#define ROW_PINS_E  0x0C                   // PE2, PE3 = r7, r8
#define COL_PINS_D  0x0F                   // PD0-PD3 = c1-c4
#define COL_PINS_E  0x33                   // PE0 = c5, PE4 = c6, PE5 = c7, PE1 = c8

// ADC channel for each column, in sequencer step order c1..c8:
// c1 AIN7, c2 AIN6, c3 AIN5, c4 AIN4, c5 AIN3, c6 AIN9, c7 AIN8, c8 AIN2
#define COL_ADC_MUX 0x28934567

// Row enable bit for each row, and which port it is on (0 = Port B, 1 = Port E).
static const uint32_t RowMask[NUM_ROWS] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x04, 0x08};
static const uint8_t  RowOnE[NUM_ROWS]  = {0, 0, 0, 0, 0, 0, 1, 1};

// Detection results from the most recent scan.
uint8_t SensorState[NUM_SENSORS];

// Column voltage of every cell with its row on, in mV (USE_ADC = 1).
int16_t CellMV[NUM_SENSORS];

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

#if USE_ADC

// Sample all eight columns once. mv[c] = voltage of column c in millivolts.
static void Columns_ReadMV(int16_t mv[NUM_COLS]){
  int col;
  ADC0_PSSI_R = 0x01;                              // start sequencer 0
  while((ADC0_RIS_R & 0x01) == 0){};               // wait for all 8 samples
  for(col = 0; col < NUM_COLS; col++){
    uint32_t raw = ADC0_SSFIFO0_R & 0xFFF;         // 12 bits, 0-4095 = 0-3.3V
    mv[col] = (int16_t)((raw * 3300) / 4095);
  }
  ADC0_ISC_R = 0x01;                               // clear the done flag
}

// Bit c = 1 when column c is below the voltage reference.
static uint8_t Columns_BelowRef(const int16_t mv[NUM_COLS]){
  uint8_t low = 0;
  int col;
  for(col = 0; col < NUM_COLS; col++){
    if(mv[col] < THRESH_MV) low |= (uint8_t)(1 << col);
  }
  return low;
}

#else

// Read all eight columns. Bit c = 1 when column c is LOW (sensor conducting).
static uint8_t Columns_ReadLow(void){
  uint32_t d = GPIO_PORTD_DATA_R;
  uint32_t e = GPIO_PORTE_DATA_R;
  uint8_t high = (uint8_t)((d & 0x0F)                  // c1-c4 = PD0-PD3
                         | ((e & 1) << 4)              // c5 = PE0
                         | (((e >> 4) & 1) << 5)       // c6 = PE4
                         | (((e >> 5) & 1) << 6)       // c7 = PE5
                         | (((e >> 1) & 1) << 7));     // c8 = PE1
  return (uint8_t)~high;
}

#endif


// Set up the row outputs and column inputs.
void Matrix_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x1A;                       // activate ports B, D, E
  while((SYSCTL_PRGPIO_R & 0x1A) != 0x1A){};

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

#if USE_ADC
  // Columns as analog inputs: PD0-PD3 and PE0, PE1, PE4, PE5.
  // Only safe because the column pull-ups go to 3.3V.
  GPIO_PORTD_DIR_R   &= ~COL_PINS_D;               // inputs
  GPIO_PORTD_AFSEL_R |=  COL_PINS_D;               // alternate function
  GPIO_PORTD_DEN_R   &= ~COL_PINS_D;               // digital off
  GPIO_PORTD_PUR_R   &= ~COL_PINS_D;               // no internal pull-up in analog mode
  GPIO_PORTD_AMSEL_R |=  COL_PINS_D;               // analog on

  GPIO_PORTE_DIR_R   &= ~COL_PINS_E;
  GPIO_PORTE_AFSEL_R |=  COL_PINS_E;
  GPIO_PORTE_DEN_R   &= ~COL_PINS_E;
  GPIO_PORTE_PUR_R   &= ~COL_PINS_E;
  GPIO_PORTE_AMSEL_R |=  COL_PINS_E;

  // ADC0, sample sequencer 0: 8 steps, one per column, software trigger.
  SYSCTL_RCGCADC_R |= 0x01;                        // activate ADC0
  while((SYSCTL_PRADC_R & 0x01) == 0){};
  ADC0_PC_R      = 0x07;                           // 1 Msps
  ADC0_SSPRI_R   = 0x3210;                         // sequencer 0 highest priority
  ADC0_ACTSS_R  &= ~0x01;                          // disable SS0 while configuring
  ADC0_EMUX_R   &= ~0x000F;                        // SS0 started by software
  ADC0_SSMUX0_R  = COL_ADC_MUX;                    // c1..c8 channels
  ADC0_SSCTL0_R  = 0x60000000;                     // step 7 is the last, set the done flag
  ADC0_SAC_R     = ADC_AVG;                        // hardware averaging
  ADC0_IM_R     &= ~0x01;                          // no interrupt, polled
  ADC0_ACTSS_R  |=  0x01;                          // enable SS0
#else
  // PD0-PD3: column inputs c1-c4.
  GPIO_PORTD_AMSEL_R &= ~COL_PINS_D;
  GPIO_PORTD_PCTL_R  &= ~0x0000FFFF;
  GPIO_PORTD_AFSEL_R &= ~COL_PINS_D;
  GPIO_PORTD_DIR_R   &= ~COL_PINS_D;               // inputs
  GPIO_PORTD_PUR_R   |=  COL_PINS_D;               // internal pull-up on, same as the v10 tester
  GPIO_PORTD_DEN_R   |=  COL_PINS_D;

  // PE0, PE4, PE5, PE1: column inputs c5, c6, c7, c8.
  // None of these pins are locked, so no unlock is needed.
  GPIO_PORTE_AMSEL_R &= ~COL_PINS_E;
  GPIO_PORTE_PCTL_R  &= ~0x00FF00FF;               // PE0, PE1, PE4, PE5 as GPIO
  GPIO_PORTE_AFSEL_R &= ~COL_PINS_E;
  GPIO_PORTE_DIR_R   &= ~COL_PINS_E;
  GPIO_PORTE_PUR_R   |=  COL_PINS_E;
  GPIO_PORTE_DEN_R   |=  COL_PINS_E;
#endif

  Rows_Off();                                      // all rows off to start
}





// Light one row of emitters at a time and read every column during that row.
// A column reads LOW when its phototransistor sees the lit emitter.
void Matrix_Scan(void){
  uint8_t offLow, onLow, det;
  int row, col;
#if USE_ADC
  int16_t offMV[NUM_COLS], onMV[NUM_COLS];
#endif

  for(row = 0; row < NUM_ROWS; row++){
    Rows_Off();                                    // gap: every emitter off
    Delay_us(GAP_US);
#if USE_ADC
    Columns_ReadMV(offMV);
    offLow = Columns_BelowRef(offMV);              // columns already below the reference with nothing lit
#else
    offLow = Columns_ReadLow();                    // columns already LOW with nothing lit
#endif

    Row_On(row);                                   // this row on
    Delay_us(SETTLE_US);                           // let emitter and sensor settle
#if USE_ADC
    Columns_ReadMV(onMV);
    onLow = Columns_BelowRef(onMV);                // columns below the reference with this row lit
    for(col = 0; col < NUM_COLS; col++){
      CellMV[row * NUM_COLS + col] = onMV[col];
    }
#else
    onLow = Columns_ReadLow();
#endif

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
