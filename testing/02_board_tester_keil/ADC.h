// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: ADC functions.

// File name: ADC.h
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Public interface for the column voltage module. Only five column pins have
// an ADC input on this chip: c1 PD0 AIN7, c2 PD1 AIN6, c3 PD2 AIN5,
// c4 PD3 AIN4 and c8 PE1 AIN2. Columns c5 PD6, c6 PD7 and c7 PF0 have none.

#ifndef ADC_H
#define ADC_H

#include <stdint.h>

void     ADC_Init(void);
int      ADC_ColumnHasInput(uint8_t col);   // col = 0..7, 1 = has an ADC input
uint32_t ADC_ColumnMv(uint8_t col);         // col = 0..7, voltage in mV

#endif
