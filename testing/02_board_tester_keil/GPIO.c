// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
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
// Sets up ports B, D, E and F for the sensor matrix and the board's LEDs and
// button. Row pins have internal pull-downs so every MOSFET stays off when a
// row is not driven. PD7 and PF0 are locked at reset and are unlocked here.
// The column pins have NO internal pull-up or pull-down: the board's 10k
// column pull-ups go to 5V, and an internal pull-up would push current from
// 5V into the chip's 3.3V rail.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "GPIO.h"

#define ROW_PINS_B  0x3F                                     // PB0-PB5
#define ROW_PINS_E  0x0C                                     // PE2, PE3
#define ROWS_B      (*((volatile uint32_t *)0x400050FC))     // PB0-PB5 bit-specific
#define ROWS_E      (*((volatile uint32_t *)0x40024030))     // PE2, PE3 bit-specific

// Bit-specific address and pin bit of each row, r1..r8
static const uint32_t RowAddr[8] = {0x40005004, 0x40005008, 0x40005010, 0x40005020,
                                    0x40005040, 0x40005080, 0x40024010, 0x40024020};
static const uint8_t  RowBit[8]  = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x04, 0x08};

static uint8_t RowMask = 0x03;   // which rows are currently outputs

void Rows_SetCount(uint8_t rows){
  uint8_t i, dirB = 0, dirE = 0;
  ROWS_B = 0; ROWS_E = 0;                          // everything off first
  RowMask = (uint8_t)((rows >= 8) ? 0xFF : ((1u << rows) - 1));
  for(i = 0; i < 8; i++){
    if(!(RowMask & (1u << i))) continue;
    if(i < 6) dirB |= RowBit[i]; else dirE |= RowBit[i];
  }
  GPIO_PORTB_DIR_R = dirB;                         // unused rows stay inputs (pull-down keeps gates off)
  GPIO_PORTE_DIR_R = (GPIO_PORTE_DIR_R & ~ROW_PINS_E) | dirE;
}

void Rows_Off(void){
  ROWS_B = 0;
  ROWS_E = 0;
}

void Row_On(uint8_t r){
  Rows_Off();
  if(r < 8 && (RowMask & (1u << r))) *((volatile uint32_t *)RowAddr[r]) = RowBit[r];
}

uint8_t Columns_ReadLow(uint8_t cols){
  uint32_t d = GPIO_PORTD_DATA_R, f = GPIO_PORTF_DATA_R, e = GPIO_PORTE_DATA_R;
  uint8_t high = (uint8_t)((d & 0x0F)                    // c1-c4 = PD0-PD3
                         | (((d >> 6) & 1) << 4)         // c5 = PD6
                         | (((d >> 7) & 1) << 5)         // c6 = PD7
                         | ((f & 1) << 6)                // c7 = PF0
                         | (((e >> 1) & 1) << 7));       // c8 = PE1
  uint8_t colMask = (uint8_t)((cols >= 8) ? 0xFF : ((1u << cols) - 1));
  return (uint8_t)(~high & colMask);
}

void GPIO_Init(uint8_t rows){
  SYSCTL_RCGCGPIO_R |= 0x3B;                       // activate ports A, B, D, E, F
  while((SYSCTL_PRGPIO_R & 0x3B) != 0x3B){}

  // PB0-PB5: row gates r1-r6. PB6/PB7 left alone (tied to PD0/PD1).
  GPIO_PORTB_AMSEL_R = 0;
  GPIO_PORTB_PCTL_R  = 0;
  GPIO_PORTB_AFSEL_R = 0;
  GPIO_PORTB_DIR_R   = 0;
  GPIO_PORTB_PUR_R   = 0;
  GPIO_PORTB_PDR_R   = ROW_PINS_B;
  GPIO_PORTB_DEN_R   = ROW_PINS_B;
  GPIO_PORTB_DR8R_R |= ROW_PINS_B;                 // 8 mA drive: gates switch faster

  // PE2, PE3: row gates r7, r8
  GPIO_PORTE_AMSEL_R &= ~ROW_PINS_E;
  GPIO_PORTE_PCTL_R  &= ~0x0000FF00;
  GPIO_PORTE_AFSEL_R &= ~ROW_PINS_E;
  GPIO_PORTE_PUR_R   &= ~ROW_PINS_E;
  GPIO_PORTE_PDR_R   |= ROW_PINS_E;
  GPIO_PORTE_DEN_R   |= ROW_PINS_E;
  GPIO_PORTE_DR8R_R  |= ROW_PINS_E;

  // PD0-PD3, PD6, PD7: column inputs c1-c6 (PD7 is locked)
  GPIO_PORTD_LOCK_R = GPIO_LOCK_KEY;
  GPIO_PORTD_CR_R  |= 0x80;
  GPIO_PORTD_AMSEL_R &= ~0xCF;
  GPIO_PORTD_PCTL_R  &= ~0xFF00FFFF;
  GPIO_PORTD_AFSEL_R &= ~0xCF;
  GPIO_PORTD_DIR_R   &= ~0xCF;
  GPIO_PORTD_PUR_R   &= ~0xCF;                     // internal pull-up OFF: the 10k goes to 5V
  GPIO_PORTD_PDR_R   &= ~0xCF;
  GPIO_PORTD_DEN_R   |= 0xCF;

  // PE1: column input c8
  GPIO_PORTE_AMSEL_R &= ~0x02;
  GPIO_PORTE_PCTL_R  &= ~0x000000F0;
  GPIO_PORTE_AFSEL_R &= ~0x02;
  GPIO_PORTE_DIR_R   &= ~0x02;
  GPIO_PORTE_PUR_R   &= ~0x02;                     // internal pull-up OFF: the 10k goes to 5V
  GPIO_PORTE_PDR_R   &= ~0x02;
  GPIO_PORTE_DEN_R   |= 0x02;

  Rows_SetCount(rows);

  // PF0 column c7, PF1 unused input, PF2/PF3 board LEDs, PF4 SW1 (PF0 is locked)
  GPIO_PORTF_LOCK_R = GPIO_LOCK_KEY;
  GPIO_PORTF_CR_R  |= 0x01;
  GPIO_PORTF_AMSEL_R &= ~0x1F;
  GPIO_PORTF_PCTL_R  &= ~0x000FFFFF;
  GPIO_PORTF_AFSEL_R &= ~0x1F;
  GPIO_PORTF_DIR_R    = (GPIO_PORTF_DIR_R & ~0x13) | 0x0C;
  GPIO_PORTF_PUR_R    = (GPIO_PORTF_PUR_R & ~0x01) | 0x12;  // PF0 column: pull-up OFF; PF1, PF4 (SW1) pulled up
  GPIO_PORTF_PDR_R   &= ~0x01;
  GPIO_PORTF_DEN_R   |= 0x1F;
  BOARD_BLUE = 0;
  BOARD_GREEN = 0;
}
