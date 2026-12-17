// TEST CODE: version 18 (Dec 14): working version on Dec 14 with noise thresholds, pulsed emitters and drift tracking.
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
// Per-cell change (USE_ADC = 1): every column pin is also an ADC input. For
// each row the eight column voltages are sampled with every row off, then
// again with the row on. A cell's signal is
//     rows-off voltage - row-on voltage
// which is the same signal the v14 tester shows. At power-up, with the board
// empty, Matrix_Calibrate averages each cell's signal to get its own empty
// value. Every cell also has its own threshold from PieceRiseMV, the rise it
// actually showed with a piece on it: it turns on when its signal rises more
// than ON_PERCENT of that and off when the rise falls below OFF_PERCENT. Weak
// sensors get a low threshold and strong sensors a high one. ADC0 sample sequencer 0 samples
// all eight columns in one go. This is only safe because the external 10k
// pull-ups go to 3.3V.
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

// Debug values (USE_ADC = 1), in mV.
int16_t CellDropMV[NUM_SENSORS];                   // signal on the last scan
int16_t CellEmptyMV[NUM_SENSORS];                  // empty value from Matrix_Calibrate
int16_t CellChangeMV[NUM_SENSORS];                 // signal minus empty value
int16_t CellOnRiseMV[NUM_SENSORS];                 // rise needed to turn on
int16_t CellNoiseMV[NUM_SENSORS];                  // empty-board noise from Matrix_Calibrate (std dev)
static int16_t CellOffRiseMV[NUM_SENSORS];         // rise below which it turns off

// How much each cell's signal rose with a piece on it, in mV, measured over the
// serial port on 2026-12-14 with all 64 pieces on (no wood cover, SETTLE_US 2000,
// GAP_US 2000, ADC_AVG 4). Each cell's threshold is a percentage of its own rise.
// The previous table (measured at home with the wood cover) is saved in
// backup_before_light_test\GPIO_house_table.c.
// Measure again if the timing, cover, pieces or sensors change.
//                                         c1    c2    c3    c4    c5    c6    c7    c8
static const int16_t PieceRiseMV[NUM_SENSORS] = {
  /*r1*/                                  872,  912,  830,  811,  829,  787,  828,  882,
  /*r2*/                                  616,  666,  631,  599,  603,  564,  630,  663,
  /*r3*/                                  623,  659,  637,  613,  593,  568,  633,  660,
  /*r4*/                                  620,  668,  634,  607,  605,  573,  630,  671,
  /*r5*/                                  623,  674,  637,  611,  616,  582,  647,  668,
  /*r6*/                                  619,  670,  632,  616,  607,  581,  625,  665,
  /*r7*/                                  620,  669,  634,  617,  596,  573,  637,  664,
  /*r8*/                                  622,  649,  613,  601,  400,  576,  613,  665};   // r8c5 lowered: rises only ~225-385 (sits in more light)

// Debounce: a row's result is only accepted after two scans in a row agree.
static uint8_t LastDet[NUM_ROWS];

// Each cell's last AVG_SCANS signals: the scan uses their average, which
// halves the random noise (mostly room-light flicker) for AVG_SCANS = 4.
static int16_t Hist[NUM_SENSORS][AVG_SCANS];
static uint8_t HistIdx;

// Slow detection (see GPIO.h): each cell's signal x 2^SLOW_SHIFT, averaged slowly.
static int32_t SlowAcc[NUM_SENSORS];
int16_t CellSlowMV[NUM_SENSORS];
int16_t CellSlowOnMV[NUM_SENSORS];
uint8_t SlowState[NUM_SENSORS];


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

// Measure one row: drop[c] = rows-off voltage - row-on voltage for column c.
#if PULSES <= 1
static void Row_ReadDrops(int row, int16_t drop[NUM_COLS]){
  int16_t offMV[NUM_COLS], onMV[NUM_COLS];
  int col;
  Rows_Off();                                      // gap: every emitter off
  Delay_us(GAP_US);
  Columns_ReadMV(offMV);                           // column voltages with nothing lit
  Row_On(row);                                     // this row on
  Delay_us(SETTLE_US);                             // let emitter and sensor settle
  Columns_ReadMV(onMV);                            // column voltages with this row lit
  for(col = 0; col < NUM_COLS; col++){
    drop[col] = (int16_t)(offMV[col] - onMV[col]);
  }
}
#else
// Multi-pulse: off, on, off, on, ... off. Each on reading is compared with the
// average of the off readings just before and just after it, so room light that
// is rising or falling (120 Hz lamp flicker) cancels out; the PULSES results are
// then averaged.
static void Row_ReadDrops(int row, int16_t drop[NUM_COLS]){
  int16_t offA[NUM_COLS], offB[NUM_COLS], onMV[NUM_COLS];
  int32_t sum[NUM_COLS];
  int col, k;
  for(col = 0; col < NUM_COLS; col++) sum[col] = 0;
  Rows_Off();
  Delay_us(PULSE_OFF_US);                          // first gap: let the last row fade
  Columns_ReadMV(offA);
  for(k = 0; k < PULSES; k++){
    Row_On(row);
    Delay_us(PULSE_ON_US);
    Columns_ReadMV(onMV);
    Rows_Off();
    Delay_us(PULSE_OFF_US);
    Columns_ReadMV(offB);
    for(col = 0; col < NUM_COLS; col++){
      sum[col] += ((int32_t)offA[col] + offB[col]) / 2 - onMV[col];
      offA[col] = offB[col];                       // this off reading starts the next pulse
    }
  }
  for(col = 0; col < NUM_COLS; col++) drop[col] = (int16_t)(sum[col] / PULSES);
}
#endif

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
  uint8_t det;
  int row, col;
#if USE_ADC
  int16_t drop[NUM_COLS];
#else
  uint8_t offLow, onLow;
#endif

#if USE_ADC
  Row_ReadDrops(0, drop);                          // throwaway read: row 1 jumped after the LED update
#endif
  for(row = 0; row < NUM_ROWS; row++){
#if USE_ADC
    Row_ReadDrops(row, drop);
    det = 0;
    for(col = 0; col < NUM_COLS; col++){
      int i = row * NUM_COLS + col;
      int16_t change, slowChange;
      // slow average of the raw signal: moves 1/16 of the way each scan
      SlowAcc[i] += (int32_t)drop[col] - (SlowAcc[i] >> SLOW_SHIFT);
      slowChange = (int16_t)((SlowAcc[i] >> SLOW_SHIFT) - CellEmptyMV[i]);
      CellSlowMV[i] = slowChange;
      if(SlowState[i]){ if(slowChange < CellSlowOnMV[i] * 6 / 10) SlowState[i] = 0; }
      else            { if(slowChange > CellSlowOnMV[i])          SlowState[i] = 1; }
      {                                                // average this cell's last AVG_SCANS scans
        int32_t s = 0;
        int k;
        Hist[i][HistIdx] = drop[col];
        for(k = 0; k < AVG_SCANS; k++) s += Hist[i][k];
        drop[col] = (int16_t)(s / AVG_SCANS);
      }
      change = (int16_t)(drop[col] - CellEmptyMV[i]);   // rise above its own empty value
      CellDropMV[i]   = drop[col];
      CellChangeMV[i] = change;
      if(SensorState[i]){
        if(change > CellOffRiseMV[i]) det |= (uint8_t)(1 << col);  // stays on until the rise is small
      } else {
        if(change > CellOnRiseMV[i])  det |= (uint8_t)(1 << col);  // needs its own rise to turn on
      }
#if USE_DRIFT
      // Drift tracking: an empty cell's empty value slowly follows its signal.
      // It goes by the slow average, so a weak piece (whose fast reading often
      // dips under the band) is not slowly absorbed.
      if(!SensorState[i] && !SlowState[i] && !(det & (1 << col)) &&
         change < DRIFT_BAND_MV && slowChange < DRIFT_BAND_MV){
        if(slowChange >  DRIFT_STEP_MV) slowChange =  DRIFT_STEP_MV;
        if(slowChange < -DRIFT_STEP_MV) slowChange = -DRIFT_STEP_MV;
        CellEmptyMV[i] = (int16_t)(CellEmptyMV[i] + slowChange);
      }
#endif
    }
#else
    Rows_Off();                                    // gap: every emitter off
    Delay_us(GAP_US);
    offLow = Columns_ReadLow();                    // columns already LOW with nothing lit

    Row_On(row);                                   // this row on
    Delay_us(SETTLE_US);                           // let emitter and sensor settle
    onLow = Columns_ReadLow();
    det = (uint8_t)(onLow & ~offLow);              // only columns this row pulled LOW
#endif

    if(det != LastDet[row]){                       // changed since last scan: wait for a second look
      LastDet[row] = det;
      continue;
    }
    for(col = 0; col < NUM_COLS; col++){
      SensorState[row * NUM_COLS + col] = (det >> col) & 1;
    }
  }

#if USE_ADC
  HistIdx = (uint8_t)((HistIdx + 1) % AVG_SCANS);   // next scan fills the next history slot
#endif
  Rows_Off();                                      // leave all rows off
}


// Record every cell's empty value: the average of CAL_SCANS signals taken with
// the board empty. Takes about CAL_SCANS x 8 x (GAP_US + SETTLE_US).
void Matrix_Calibrate(void){
#if USE_ADC
  int32_t sum[NUM_SENSORS];
  int32_t sumSq[NUM_SENSORS];                             // for each cell's noise
  int16_t drop[NUM_COLS];
  int i, n, row, col;

  for(i = 0; i < NUM_SENSORS; i++){ sum[i] = 0; sumSq[i] = 0; }
  for(n = 0; n < CAL_SCANS; n++){
    for(row = 0; row < NUM_ROWS; row++){
      Row_ReadDrops(row, drop);
      for(col = 0; col < NUM_COLS; col++){
        sum[row * NUM_COLS + col]   += drop[col];
        sumSq[row * NUM_COLS + col] += (int32_t)drop[col] * drop[col];
      }
    }
  }
  Rows_Off();
  for(i = 0; i < NUM_SENSORS; i++){
    int32_t rise, onRise, offRise;
    CellEmptyMV[i] = (int16_t)(sum[i] / CAL_SCANS);
    SensorState[i] = 0;
    SlowAcc[i] = (int32_t)CellEmptyMV[i] << SLOW_SHIFT;  // slow average starts at the empty value
    SlowState[i] = 0;
    {                                                     // slow threshold from the raw noise
      int32_t m = sum[i] / CAL_SCANS;
      int32_t v = sumSq[i] / CAL_SCANS - m * m, raw = 0, slowOn;
      if(v < 0) v = 0;
      while((raw + 1) * (raw + 1) <= v) raw++;            // raw noise (std dev), mV
      slowOn = raw * 18 / 100 * SLOW_MULT;                // a 1/16 average keeps ~18% of it
      if(slowOn < SLOW_MIN_ON_MV) slowOn = SLOW_MIN_ON_MV;
      if(slowOn > SLOW_MAX_ON_MV) slowOn = SLOW_MAX_ON_MV;
      CellSlowOnMV[i] = (int16_t)slowOn;
    }
#if USE_NOISE_THRESHOLD
    {                                                     // threshold from this cell's own noise
      int32_t mean = sum[i] / CAL_SCANS;
      int32_t var  = sumSq[i] / CAL_SCANS - mean * mean;  // variance, mV^2
      int32_t sd   = 0;
      if(var < 0) var = 0;
      while((sd + 1) * (sd + 1) <= var) sd++;             // square root: standard deviation, mV
      sd = sd * 10 / AVG_NOISE_DIV10;                     // noise left after AVG_SCANS-scan averaging
      CellNoiseMV[i] = (int16_t)sd;
      onRise = sd * NOISE_MULT;
      if(onRise < NOISE_MIN_ON_MV) onRise = NOISE_MIN_ON_MV;
      if(i < NUM_COLS && onRise < ROW1_MIN_ON_MV) onRise = ROW1_MIN_ON_MV;   // row 1 jumps more
      if(onRise > NOISE_MAX_ON_MV) onRise = NOISE_MAX_ON_MV;
      CellOnRiseMV[i]  = (int16_t)onRise;
      CellOffRiseMV[i] = (int16_t)(onRise * NOISE_OFF_PERCENT / 100);
      (void)rise; (void)offRise;
      continue;
    }
#endif
#if !USE_RISE_TABLE
    CellOnRiseMV[i]  = ON_RISE_MV;                        // same threshold for every cell
    CellOffRiseMV[i] = OFF_RISE_MV;
    (void)rise; (void)onRise; (void)offRise;
    continue;
#endif
    rise    = PieceRiseMV[i];                             // measured rise with a piece
    if(rise <= 0) rise = UNKNOWN_RISE_MV;                 // not measured yet
    onRise  = (rise * ON_PERCENT)  / 100;
    offRise = (rise * OFF_PERCENT) / 100;
    if(onRise  < MIN_RISE_MV)     onRise  = MIN_RISE_MV;
    if(offRise < MIN_RISE_MV / 2) offRise = MIN_RISE_MV / 2;
    if(offRise >= onRise)         offRise = onRise / 2;
    CellOnRiseMV[i]  = (int16_t)onRise;
    CellOffRiseMV[i] = (int16_t)offRise;
    SensorState[i] = 0;
  }
  for(row = 0; row < NUM_ROWS; row++) LastDet[row] = 0;
  for(i = 0; i < NUM_SENSORS; i++){                    // start every average at the empty value
    int k;
    for(k = 0; k < AVG_SCANS; k++) Hist[i][k] = CellEmptyMV[i];
  }
  HistIdx = 0;
#endif
}
