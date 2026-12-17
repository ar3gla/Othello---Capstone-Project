// TEST CODE: my first LED + IR sensor test, started on a 2x2 grid and grown to 4x4. Covering a sensor turns its LED off.
// This file: first 2x2 LED and sensor test.

// WS2812_Sensors.c
// Runs on TM4C123
// 2x2 IR matrix. Rows PB0/PB1 drive MOSFET gates, columns PE0/PE1 are read.

#include <stdint.h>
#include "tm4c123gh6pm.h"

#define NUM_LEDS     11
#define NUM_ROWS     2
#define NUM_COLS     4
#define NUM_SENSORS  (NUM_ROWS * NUM_COLS)
#define COL_MASK     0x0F        // PE0-PE3 are the four column lines

uint8_t LEDBuffer[NUM_LEDS][3];   // GRB order, one row per LED

// Which LED each sensor lights. Index = row * NUM_COLS + col.
// All eight grid positions are populated.
//   0 = r0c0   1 = r0c1   2 = r0c2   3 = r0c3
//   4 = r1c0   5 = r1c1   6 = r1c2   7 = r1c3
const int SensorToLED[NUM_SENSORS] = {0, 1, 2, 3,
                                      4, 5, 6, 7};

// Row enable bit on Port B for each row.
const uint32_t RowMask[NUM_ROWS] = {0x01, 0x02};   // PB0, PB1

// One bit per sensor, 1 = detected. Filled in by Matrix_Scan.
uint8_t SensorState[NUM_SENSORS];


// configure the system to get its clock from the PLL at 80 MHz
void PLL_Init(void){
  SYSCTL_RCC2_R |= SYSCTL_RCC2_USERCC2;
  SYSCTL_RCC2_R |= SYSCTL_RCC2_BYPASS2;
  SYSCTL_RCC_R  &= ~SYSCTL_RCC_XTAL_M;
  SYSCTL_RCC_R  += SYSCTL_RCC_XTAL_16MHZ;
  SYSCTL_RCC2_R &= ~SYSCTL_RCC2_OSCSRC2_M;
  SYSCTL_RCC2_R += SYSCTL_RCC2_OSCSRC2_MO;
  SYSCTL_RCC2_R &= ~SYSCTL_RCC2_PWRDN2;
  SYSCTL_RCC2_R |= SYSCTL_RCC2_DIV400;
  SYSCTL_RCC2_R = (SYSCTL_RCC2_R & ~0x1FC00000) + (4 << 22);   // 80 MHz
  while((SYSCTL_RIS_R & SYSCTL_RIS_PLLLRIS) == 0){};
  SYSCTL_RCC2_R &= ~SYSCTL_RCC2_BYPASS2;
}


// Crude busy-wait. Roughly microseconds at 80 MHz.
void Delay_us(uint32_t us){
  volatile uint32_t i;
  while(us--){
    for(i = 0; i < 10; i++){}
  }
}


// PE0-PE1 as digital inputs. Column lines.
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
//GPIO_PORTE_PUR_R   |=  0x0F;         // internal pull-ups OFF so the external
                                       // 100k column resistors set the threshold
}


// PB0-PB1 as digital outputs. Row MOSFET gates. Both start off.
void PortB_Init(void){
  volatile unsigned long delay;
  SYSCTL_RCGC2_R |= SYSCTL_RCGC2_GPIOB;
  while((SYSCTL_RCGC2_R & SYSCTL_RCGC2_GPIOB) != SYSCTL_RCGC2_GPIOB){};
  delay = SYSCTL_RCGC2_R;

  GPIO_PORTB_AMSEL_R &= ~0x03;         // disable analog on PB0-1
  GPIO_PORTB_PCTL_R  &= ~0x000000FF;   // regular GPIO function
  GPIO_PORTB_DIR_R   |=  0x03;         // PB0-1 are outputs
  GPIO_PORTB_AFSEL_R &= ~0x03;         // no alternate function
  GPIO_PORTB_DEN_R   |=  0x03;         // enable digital I/O
  GPIO_PORTB_DATA_R  &= ~0x03;         // both rows off to start
}


// SSI0 transmit on PA5
// SSIClk = 80MHz / (2 * (1 + 11)) = 3.333 MHz, 300 ns per SPI bit
void WS2812_Init(void){
  volatile unsigned long delay;
  SYSCTL_RCGCSSI_R  |= 0x01;           // activate SSI0
  SYSCTL_RCGCGPIO_R |= 0x01;           // activate port A
  delay = SYSCTL_RCGCGPIO_R;
  delay = SYSCTL_RCGCGPIO_R;

  GPIO_PORTA_AFSEL_R |= 0x20;          // alt funct on PA5
  GPIO_PORTA_PCTL_R  &= ~0x00F00000;
  GPIO_PORTA_PCTL_R  |= 0x00200000;    // PA5 as SSI0Tx
  GPIO_PORTA_AMSEL_R &= ~0x20;
  GPIO_PORTA_DEN_R   |= 0x20;
  GPIO_PORTA_DR8R_R  |= 0x20;          // 8 mA drive

  SSI0_CR1_R  = 0x00000000;            // disable SSI, master mode
  SSI0_CC_R   = 0x00000000;            // system clock
  SSI0_CPSR_R = 2;                     // prescale divider
  SSI0_CR0_R  = 0x00000B07;            // SCR=11, SPH=0, SPO=0, 8-bit
  SSI0_CR1_R |= 0x00000002;            // enable SSI
}


// Send one WS2812B byte as four SPI frames: '0' -> 1000, '1' -> 1110
void WS2812_SendByte(uint8_t b){
  uint8_t hi, lo;
  int i;
  for(i = 0; i < 4; i++){
    hi = (b & 0x80) ? 0xE0 : 0x80;
    lo = (b & 0x40) ? 0x0E : 0x08;
    while((SSI0_SR_R & 0x02) == 0){};  // wait for room in TX FIFO
    SSI0_DR_R = hi | lo;
    b <<= 2;
  }
}


void WS2812_Show(void){
  volatile unsigned long wait;
  int i, c;
  for(i = 0; i < NUM_LEDS; i++){
    for(c = 0; c < 3; c++){
      WS2812_SendByte(LEDBuffer[i][c]);
    }
  }
  while(SSI0_SR_R & 0x10){};           // wait for BSY to clear
  wait = 2500;                         // latch
  while(wait) wait--;
}


void WS2812_SetColor(int n, uint8_t red, uint8_t green, uint8_t blue){
  if(n < 0 || n >= NUM_LEDS) return;
  LEDBuffer[n][0] = green;             // WS2812B wants G, then R, then B
  LEDBuffer[n][1] = red;
  LEDBuffer[n][2] = blue;
}


void WS2812_AllOff(void){
  int i;
  for(i = 0; i < NUM_LEDS; i++){
    WS2812_SetColor(i, 0, 0, 0);
  }
}


// Light one row's emitters at a time, read both columns during that row.
// A column reads LOW when its phototransistor sees the lit emitter.
void Matrix_Scan(void){
  uint32_t cols;
  int row, col;

  for(row = 0; row < NUM_ROWS; row++){
    GPIO_PORTB_DATA_R &= ~0x03;                 // all rows off
    GPIO_PORTB_DATA_R |= RowMask[row];          // this row on

    Delay_us(3000);                             // let emitter and sensor settle
                                                // raise further if detection is weak

    cols = GPIO_PORTE_DATA_R & COL_MASK;        // read all four columns

    for(col = 0; col < NUM_COLS; col++){
      SensorState[row * NUM_COLS + col] = ((cols & (1 << col)) == 0);
    }
  }

  GPIO_PORTB_DATA_R &= ~0x03;                   // leave all rows off
}


int main(void){
  int i;

  PLL_Init();
  PortE_Init();
  PortB_Init();
  WS2812_Init();

  // flashes blue to verify leds
  for(i = 0; i < NUM_LEDS; i++){
    WS2812_SetColor(i, 0, 0, 40);      // blue
  }
  WS2812_Show();
  Delay_us(400000);                    // ~400 ms
  WS2812_AllOff();
  WS2812_Show();

  while(1){
    Matrix_Scan();

    for(i = 0; i < NUM_SENSORS; i++){
      if(SensorToLED[i] < 0) continue;               // no sensor at this position
      if(SensorState[i]){
        WS2812_SetColor(SensorToLED[i], 0, 40, 0);   // detected -> green
      } else {
        WS2812_SetColor(SensorToLED[i], 0, 0, 0);    // clear -> off
      }
    }
    WS2812_Show();
    Delay_us(20000);                   // ~20 ms between scans
  }
}