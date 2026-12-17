// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: ADC setup for reading the columns.

// File name: ADC.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Uses ADC0 sample sequencer 3 (one sample, software trigger) to measure a
// column voltage. The column pin is switched to analog only for the
// measurement, with its internal pull-up off so the reading shows the real
// circuit (10k pull-up and sensor), and then returned to a digital input.

#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "ADC.h"
#include "Timer.h"

// GPIO register offsets from a port's base address
#define GPIO_AFSEL  0x420
#define GPIO_PUR    0x510
#define GPIO_DEN    0x51C
#define GPIO_AMSEL  0x528
#define PREG(port, off)  (*((volatile uint32_t *)((port) + (off))))

#define PORTD_BASE  0x40007000
#define PORTE_BASE  0x40024000

// Column c1..c8: port, pin bit and ADC channel (0 port = no ADC input)
static const uint32_t ColPort[8] = {PORTD_BASE, PORTD_BASE, PORTD_BASE, PORTD_BASE, 0, 0, 0, PORTE_BASE};
static const uint8_t  ColBit[8]  = {0x01, 0x02, 0x04, 0x08, 0, 0, 0, 0x02};
static const uint8_t  ColChan[8] = {7, 6, 5, 4, 0, 0, 0, 2};

void ADC_Init(void){
  SYSCTL_RCGCADC_R |= 0x01;                // activate ADC0
  while((SYSCTL_PRADC_R & 0x01) == 0){}
  ADC0_PC_R = 0x01;                        // 125k samples/s
  ADC0_ACTSS_R &= ~0x08;                   // sequencer 3 off while configuring
  ADC0_EMUX_R &= ~0xF000;                  // software trigger
  ADC0_SSCTL3_R = 0x06;                    // one sample, end + interrupt flag
  ADC0_ACTSS_R |= 0x08;
}

// Average of 16 samples on one channel, in mV
static uint32_t ADC_SampleMv(uint8_t ch){
  uint32_t sum = 0, i;
  ADC0_SSMUX3_R = ch;
  for(i = 0; i < 16; i++){
    ADC0_PSSI_R = 0x08;                    // start a conversion
    while((ADC0_RIS_R & 0x08) == 0){}
    sum += ADC0_SSFIFO3_R & 0xFFF;
    ADC0_ISC_R = 0x08;                     // clear the flag
  }
  return ((sum / 16) * 3300UL) / 4095UL;
}

int ADC_ColumnHasInput(uint8_t col){
  return (col < 8) && (ColPort[col] != 0);
}

uint32_t ADC_ColumnMv(uint8_t col){
  uint32_t port, mv, pur;
  uint8_t bit;
  if(!ADC_ColumnHasInput(col)) return 0;
  port = ColPort[col];
  bit  = ColBit[col];
  pur  = PREG(port, GPIO_PUR) & bit;
  PREG(port, GPIO_PUR)   &= ~bit;          // internal pull-up off
  PREG(port, GPIO_DEN)   &= ~bit;
  PREG(port, GPIO_AFSEL) |= bit;
  PREG(port, GPIO_AMSEL) |= bit;
  Delay_us(50);
  mv = ADC_SampleMv(ColChan[col]);
  PREG(port, GPIO_AMSEL) &= ~bit;          // back to a digital input
  PREG(port, GPIO_AFSEL) &= ~bit;
  PREG(port, GPIO_DEN)   |= bit;
  PREG(port, GPIO_PUR)   |= pur;
  return mv;
}
