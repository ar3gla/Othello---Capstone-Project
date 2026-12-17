// TEST CODE: my first LED + IR sensor test, started on a 2x2 grid and grown to 4x4. Covering a sensor turns its LED off.
// This file: sensor matrix code (rows, columns, reading the sensors).

// File name: GPIO.c
// Course number: CECS 490B
// Term: Spring 2026
// Project number: Othello
// Project description: 4x4 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Adrian Gustilo, Alfredo Regla, Gerald Calero, Paris Talebi
//
// Description:
// Configures the general purpose I/O used by the infrared sensor matrix and
// implements the row scanning routine. Port B drives the gates of the row
// MOSFETs that switch each row of infrared emitters. Port E reads the column
// lines, where every column is shared by all four rows and held high by an
// external pull-up resistor. Because four sensors share one column line, the
// scan energizes a single row at a time so a low reading can only have come
// from the cell in the row that is currently lit.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "PLL.h"
#include "GPIO.h"


// Row enable bit on Port B for each row.
static const uint32_t RowMask[NUM_ROWS] = {0x01, 0x02, 0x04, 0x08};   // PB0-PB3

// Detection results from the most recent scan.
uint8_t SensorState[NUM_SENSORS];


// PE0-PE3 as digital inputs. These are the column lines.
void PortE_Init(void){
  volatile unsigned long delay;
  SYSCTL_RCGC2_R |= SYSCTL_RCGC2_GPIOE;
  while((SYSCTL_RCGC2_R & SYSCTL_RCGC2_GPIOE) != SYSCTL_RCGC2_GPIOE){};
  delay = SYSCTL_RCGC2_R;

  GPIO_PORTE_AMSEL_R &= ~COL_MASK;     // disable analog on PE0-3
  GPIO_PORTE_PCTL_R  &= ~0x0000FFFF;   // regular GPIO function
  GPIO_PORTE_DIR_R   &= ~COL_MASK;     // PE0-3 are inputs
  GPIO_PORTE_AFSEL_R &= ~COL_MASK;     // no alternate function
  GPIO_PORTE_DEN_R   |=  COL_MASK;     // enable digital I/O
	GPIO_PORTE_PUR_R   |=  COL_MASK;     // internal pulls  ~ 20k in parallel with 50k 
}


// PB0-PB3 as digital outputs. These drive the row MOSFET gates.
void PortB_Init(void){
  volatile unsigned long delay;
  SYSCTL_RCGC2_R |= SYSCTL_RCGC2_GPIOB;
  while((SYSCTL_RCGC2_R & SYSCTL_RCGC2_GPIOB) != SYSCTL_RCGC2_GPIOB){};
  delay = SYSCTL_RCGC2_R;

  GPIO_PORTB_AMSEL_R &= ~0x0F;         // disable analog on PB0-3
  GPIO_PORTB_PCTL_R  &= ~0x0000FFFF;   // regular GPIO function
  GPIO_PORTB_DIR_R   |=  0x0F;         // PB0-3 are outputs
  GPIO_PORTB_AFSEL_R &= ~0x0F;         // no alternate function
  GPIO_PORTB_DEN_R   |=  0x0F;         // enable digital I/O
  GPIO_PORTB_DATA_R  &= ~0x0F;         // all rows off to start
}


// Light one row of emitters at a time and read every column during that row.
// A column reads LOW when its phototransistor sees the lit emitter.
void Matrix_Scan(void){
  uint32_t cols;
  int row, col;

  for(row = 0; row < NUM_ROWS; row++){
    GPIO_PORTB_DATA_R &= ~0x0F;                 // all rows off
    GPIO_PORTB_DATA_R |= RowMask[row];          // this row on

    Delay_us(3000);                             // let emitter and sensor settle

    cols = GPIO_PORTE_DATA_R & COL_MASK;        // read all four columns at once

    for(col = 0; col < NUM_COLS; col++){
      SensorState[row * NUM_COLS + col] = ((cols & (1 << col)) == 0);                 }
  }

  GPIO_PORTB_DATA_R &= ~0x0F;                   // leave all rows off
}