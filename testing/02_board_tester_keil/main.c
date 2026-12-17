// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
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
// Othello board tester, firmware v10. Brings up the clock, pins, serial port
// and ADC, then loops forever: it collects serial characters into a line and
// runs each complete line as a command, advances the sensor scan by one step,
// and runs the LED test when SW1 is pressed. The serial link runs at 115200
// 8N1 over the LaunchPad's debug USB port; the tester web page talks to it.

#include <stdint.h>
#include "PLL.h"
#include "Timer.h"
#include "GPIO.h"
#include "UART.h"
#include "ADC.h"
#include "Scan.h"
#include "WS2812.h"
#include "Commands.h"

static char     Line[512];
static uint16_t LineLen = 0;

int main(void){
  char c;
  PLL_Init();                      // 80 MHz
  Timer_Init();
  GPIO_Init(NumRows);
  WS2812_Init();
  UART0_Init();
  ADC_Init();
  Scan_Restart();

  WS2812_Fill(0, 0, 0); WS2812_Show();
  BOARD_GREEN = 0x08; Delay_ms(300); BOARD_GREEN = 0;
  UART0_OutString("OK ready\r\n");

  while(1){
    if(UART0_InCharNonBlocking(&c)){
      if(c == '\n' || c == '\r'){
        if(LineLen){ Line[LineLen] = 0; Command_Handle(Line); LineLen = 0; }
      } else if(LineLen < sizeof(Line) - 1){
        Line[LineLen++] = c;
      }
    }

    Scan_Step();

    if((SW1 & 0x10) == 0){         // SW1 pressed
      Delay_ms(30);                // debounce
      if((SW1 & 0x10) == 0){
        Rows_Off();
        WS2812_Test();
        while((SW1 & 0x10) == 0){}
        Scan_Restart();
      }
    }
  }
}
