// TEST CODE: board tester firmware. The web tester page talks to it over USB serial to scan the sensors and light the LEDs.
// This file: command functions.

// File name: Commands.h
// Course number: CECS 490B
// Term: Fall 2026
// Project number: Othello
// Project description: 8x8 IR reflective sensor matrix with WS2812B feedback
// Team #: 7
// Team members: Alfredo Regla
//
// Description:
// Public interface for the serial command handler. One command per line;
// replies start with OK or ERR.
//
//   ?              info: "OK OTHELLO fw=11 rows=R cols=C leds=L b=B"
//   D r c          matrix size (rows 1-8, cols 1-8), back to auto scan
//   G              grid: "OK G <row hex>... <ambient hex> A" (auto)
//                  or "OK G <...> M<held row>" (manual)
//   M              automatic scanning (default)
//   R i            manual: hold row i on (1-8), R 0 = all rows off
//   X              raw masks per row: "OK X <on>/<off> ..."
//   V              disabled (the column pull-ups are on 5V; analog mode is unsafe)
//   Y settle gap   scan timing in us (200-20000 each), default 4000 2000
//   F on off max   cell filter levels, default 5 2 8 (higher = steadier, slower)
//   N n            LED count (1-64)
//   B v            brightness (0-255)
//   A r g b        fill all LEDs
//   P i r g b      set one pixel (shown on S)
//   H RRGGBB...    set a full frame and show it
//   S              show the pixel buffer
//   C              clear the LEDs
//   T              LED test

#ifndef COMMANDS_H
#define COMMANDS_H

void Command_Handle(const char *s);

#endif
