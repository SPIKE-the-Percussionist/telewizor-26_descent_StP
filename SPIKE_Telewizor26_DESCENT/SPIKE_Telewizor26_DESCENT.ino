//***********************************************************************************************************************************************
//**                                                 DESCENT StP for the RAZMASYNTH TELEWIZOR 26'
//**                                                  (c) Benoit Bender & Kevin Tkac 2016/2026
//**                                            dungeon: SPIKE the Percussionist, 2026-12-27
//**
//**  One endless dungeon, seen through the explorer's eyes. It wanders by itself; the maze is worked out while walking, nothing is stored.
//**  GATE = something happens: a door, stairs or a portal right ahead, or turning around. CV = walking speed (26..54 of 63 = SPIKE's LFO range = the whole range).
//**  MENU = other walls. FX held = inverted. Random at power-up; nothing is saved.
//***********************************************************************************************************************************************
#include "src/TVout/TVout.h"                                     // our own copy: it leaves every second TV line black (SPIKE wants it so), which also gives the drawing twice the time
#include <stdint.h>

#define FX_PIN 3                                                 // buttons: LOW = pressed (26')
#define MENU_PIN 4
#define GATE_PIN 6
#define isHigh(pin) ((PIND >> (pin)) & 1)

// Memory is asked for only once (TV.begin: the screen), so this does instead of the usual 600 bytes of code: the screen comes right after the variables.
extern "C" { extern char __heap_start; void *malloc(size_t) { return &__heap_start; } void free(void *) {} }

TVout TV;
uint8_t cv, inverse;                                             // CV 0..28; 255 = black and white swapped
volatile uint8_t pic;                                            // counts pictures (the simulator watches it)
uint16_t seed = 0xBEEF;
uint8_t rnd8() { seed ^= seed << 7; seed ^= seed >> 9; seed ^= seed << 8; return seed; }
uint8_t rndN(uint8_t n) { return (uint16_t)rnd8() * n >> 8; }

#include "view.h"
#include "explorer.h"
#include "startup.h"

uint8_t readCV()                                                 // 0..63, the average of 102 quick readings, as on the other sets
{
  ADCSRA = 0x82; ADMUX = 0x40; ADCSRA |= (1 << ADSC);
  while (!(ADCSRA & 0x10));
  ADCSRA |= (1 << ADSC);
  uint16_t sum = 0;
  for (uint8_t i = 102; i; i--) { while (!(ADCSRA & 0x10)); uint16_t v = ADCL; v |= ADCH << 8; ADCSRA |= (1 << ADSC); sum += v >> 2; }
  ADCSRA = 0;
  return sum / 408;
}

void setup()
{
  TIMSK0 = 0;                                                    // no Arduino clock: it would disturb the picture
  DDRD &= ~(1 << FX_PIN | 1 << MENU_PIN | 1 << GATE_PIN); PORTD |= 1 << FX_PIN | 1 << MENU_PIN; PORTD &= ~(1 << GATE_PIN);
  PCMSK2 = 1 << GATE_PIN;                                        // the chip notes every change at the gate by itself (PCIFR), however short
  ADCSRA = 0x82;                                                 // the random start: noise in the lowest bits of all 8 analog inputs
  for (uint8_t i = 255; i; i--) { ADMUX = 0x40 | (i & 7); ADCSRA |= 1 << ADSC; while (ADCSRA & 1 << ADSC); seed = (seed << 1 | seed >> 15) ^ ADCL; i = i + (ADCH & 0); }
#ifdef SEED
  seed ^= SEED;
#endif
  if (!seed) seed = 1;
  TV.begin(NTSC, 120, 96);
#ifndef SIMTEST
#ifndef NOOPENING                                                // (the simulator's checks of the dungeon leave the opening out)
  startup();
#endif
  newLevel();
#endif
}

void loop()
{
#ifdef SIMTEST                                                   // the simulator puts the explorer somewhere
  const uint8_t r = me.remap; if (r) makeMap(); view(); if (r) me.remap = 0; pic++;
#else
  static uint8_t last, gateWas, menuT;
  if ((uint8_t)display.frames == last) TV.delay_frame(1);        // never more than one picture for each video frame
  uint8_t el = (uint8_t)display.frames - last; last += el; if (el > 8) el = 8;     // everything moves by time, so a slow picture doesn't slow the walk down
  rnd8();                                                        // keeps rolling, so when the gate comes matters too

  flash = flash > el ? flash - el : 0;
  const uint8_t v = readCV(); cv = v < 26 ? 0 : v > 54 ? 28 : v - 26;
  // gate: a change was noted, and it wasn't just the end of a long one
  const uint8_t g = isHigh(GATE_PIN);
  if (PCIFR & 1 << PCIF2) { PCIFR = 1 << PCIF2; if (g || !gateWas) gate(); }
  gateWas = g;
  // MENU: other walls at once; it has to be let go for a moment before it counts again
  if (!isHigh(MENU_PIN)) { if (!menuT) otherWalls(); menuT = 6; } else menuT = menuT > el ? menuT - el : 0;

  walk(el);
  inverse = !isHigh(FX_PIN) != (flash != 0) ? 255 : 0;           // a gate blinks once
  view(); me.remap = 0; pic++;
#endif
}
