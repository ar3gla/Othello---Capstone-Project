// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: commands sent from the web page.

// File name: Commands.c
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Parses one line from the serial port and carries out the command. The
// command letter is case-insensitive and arguments are separated by spaces
// or commas. The blue board LED is on while a command runs. See Commands.h
// for the list of commands.

#include <stdint.h>
#include "Commands.h"
#include "UART.h"
#include "GPIO.h"
#include "Scan.h"
#include "WS2812.h"
#include "Timer.h"

static const char *Skip(const char *p){
  while(*p == ' ' || *p == ',') p++;
  return p;
}

// Reads a decimal number; *v = -1 when there is none
static const char *Int(const char *p, int32_t *v){
  int32_t x = 0;
  int got = 0;
  p = Skip(p);
  while(*p >= '0' && *p <= '9'){ x = x * 10 + (*p - '0'); p++; got = 1; }
  *v = got ? x : -1;
  return p;
}

static int Hex(char c){
  if(c >= '0' && c <= '9') return c - '0';
  if(c >= 'a' && c <= 'f') return c - 'a' + 10;
  if(c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

static int Color(int32_t r, int32_t g, int32_t b){
  return r >= 0 && r < 256 && g >= 0 && g < 256 && b >= 0 && b < 256;
}

void Command_Handle(const char *s){
  int32_t a, b, r, g, bl;
  char cmd;
  s = Skip(s);
  cmd = *s;
  if(cmd >= 'a' && cmd <= 'z') cmd = (char)(cmd - 32);
  if(cmd) s++;
  BOARD_BLUE = 0x04;

  switch(cmd){
  case '?':
    UART0_OutString("OK OTHELLO fw=11 rows="); UART0_OutDec(NumRows);
    UART0_OutString(" cols="); UART0_OutDec(NumCols);
    UART0_OutString(" leds="); UART0_OutDec(NumLeds);
    UART0_OutString(" b="); UART0_OutDec(Brightness);
    UART0_OutString("\r\n");
    break;

  case 'D':
    s = Int(s, &a); Int(s, &b);
    if(a < 1 || a > 8 || b < 1 || b > 8){ UART0_OutString("ERR D rows cols (1-8)\r\n"); break; }
    NumRows = (uint8_t)a; NumCols = (uint8_t)b;
    Rows_SetCount(NumRows);
    Manual = 0; HeldRow = 0;
    Scan_Restart();
    UART0_OutString("OK D\r\n");
    break;

  case 'G': {
    uint8_t i, live = 0;
    if(Manual){
      if(HeldRow) Delay_us(SettleUs);
      live = Columns_ReadLow(NumCols);
    }
    UART0_OutString("OK G ");
    if(Manual){
      for(i = 0; i < NumRows; i++) UART0_OutHex8((HeldRow == i + 1) ? live : 0);
      UART0_OutChar(' '); UART0_OutHex8(HeldRow ? 0 : live);
      UART0_OutString(" M"); UART0_OutDec(HeldRow);
    } else {
      for(i = 0; i < NumRows; i++) UART0_OutHex8(Grid[i]);
      UART0_OutChar(' '); UART0_OutHex8(Ambient);
      UART0_OutString(" A");
    }
    UART0_OutString("\r\n");
    break;
  }

  case 'V':                                       // disabled: analog mode on a column with a 5V pull-up can damage the chip
    UART0_OutString("ERR V disabled: column pull-ups are on 5V\r\n");
    break;

  case 'F':                                       // F on off max : cell filter levels
    s = Int(s, &a); s = Int(s, &b); Int(s, &r);
    if(r < 1 || r > 30 || a < 1 || a > r || b < 0 || b >= a){ UART0_OutString("ERR F on off max (0<=off<on<=max<=30)\r\n"); break; }
    LevelOn = (uint8_t)a; LevelOff = (uint8_t)b; LevelMax = (uint8_t)r;
    Scan_Restart();
    UART0_OutString("OK F "); UART0_OutDec(LevelOn);
    UART0_OutChar(' '); UART0_OutDec(LevelOff);
    UART0_OutChar(' '); UART0_OutDec(LevelMax);
    UART0_OutString("\r\n");
    break;

  case 'X': {                                     // per row: columns LOW with row ON / all rows OFF
    uint8_t i;
    UART0_OutString("OK X");
    for(i = 0; i < NumRows; i++){
      UART0_OutChar(' '); UART0_OutHex8(RawOn[i]);
      UART0_OutChar('/'); UART0_OutHex8(RawOff[i]);
    }
    UART0_OutString("\r\n");
    break;
  }

  case 'M':
    Manual = 0; HeldRow = 0;
    Scan_Restart();
    UART0_OutString("OK M\r\n");
    break;

  case 'R':
    Int(s, &a);
    if(a < 0 || a > NumRows){ UART0_OutString("ERR R 0-rows\r\n"); break; }
    Manual = 1; HeldRow = (uint8_t)a;
    if(a == 0) Rows_Off(); else Row_On((uint8_t)(a - 1));
    UART0_OutString("OK R\r\n");
    break;

  case 'N':
    Int(s, &a);
    if(a < 1 || a > MAX_LEDS){ UART0_OutString("ERR N 1-64\r\n"); break; }
    WS2812_Fill(0, 0, 0); WS2812_Show();
    NumLeds = (uint16_t)a;
    UART0_OutString("OK N\r\n");
    break;

  case 'B':
    Int(s, &a);
    if(a < 0 || a > 255){ UART0_OutString("ERR B 0-255\r\n"); break; }
    Brightness = (uint8_t)a;
    UART0_OutString("OK B\r\n");
    break;

  case 'A':
    s = Int(s, &r); s = Int(s, &g); Int(s, &bl);
    if(!Color(r, g, bl)){ UART0_OutString("ERR A r g b\r\n"); break; }
    WS2812_Fill((uint8_t)r, (uint8_t)g, (uint8_t)bl); WS2812_Show();
    UART0_OutString("OK A\r\n");
    break;

  case 'P':
    s = Int(s, &a); s = Int(s, &r); s = Int(s, &g); Int(s, &bl);
    if(a < 0 || a >= NumLeds || !Color(r, g, bl)){ UART0_OutString("ERR P i r g b\r\n"); break; }
    WS2812_SetColor((uint32_t)a, (uint8_t)r, (uint8_t)g, (uint8_t)bl);
    UART0_OutString("OK P\r\n");
    break;

  case 'S':
    WS2812_Show();
    UART0_OutString("OK S\r\n");
    break;

  case 'Y':                                       // Y settle_us gap_us (200-20000 us each)
    s = Int(s, &a); Int(s, &b);
    if(a < 200 || a > 20000 || b < 200 || b > 20000){ UART0_OutString("ERR Y 200-20000 us\r\n"); break; }
    SettleUs = (uint32_t)a; GapUs = (uint32_t)b;
    UART0_OutString("OK Y "); UART0_OutDec(SettleUs);
    UART0_OutChar(' '); UART0_OutDec(GapUs);
    UART0_OutString("\r\n");
    break;

  case 'C':
    WS2812_Fill(0, 0, 0); WS2812_Show();
    UART0_OutString("OK C\r\n");
    break;

  case 'H': {
    uint32_t i = 0;
    s = Skip(s);
    while(i < NumLeds){
      int h[6], k, bad = 0;
      for(k = 0; k < 6; k++){ h[k] = Hex(s[k]); if(h[k] < 0) bad = 1; }
      if(bad) break;
      WS2812_SetColor(i, (uint8_t)(h[0] * 16 + h[1]), (uint8_t)(h[2] * 16 + h[3]), (uint8_t)(h[4] * 16 + h[5]));
      s += 6; i++;
    }
    WS2812_Show();
    UART0_OutString("OK H\r\n");
    break;
  }

  case 'T':
    WS2812_Test();
    UART0_OutString("OK T\r\n");
    break;

  default:
    UART0_OutString("ERR unknown\r\n");
    break;
  }
  BOARD_BLUE = 0;
}
