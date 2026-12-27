//  The dungeon through the explorer's eyes. One ray for every column, but only every 4th is really sent out: between two that hit the same wall the rest is filled in.
//  8 columns (one byte) are finished in 'buf' and then go to the screen, so nothing flickers and there's no need for a second screen.
#ifndef VIEW_H
#define VIEW_H
#pragma GCC optimize("O2")
#include "tables.h"
enum { NONE, DOOR, STAIRS_DOWN, STAIRS_UP, PORTAL };
struct Pose { uint16_t x, y, a, level, dark; int16_t hy; uint8_t wall, mode, t, clock, sx, sy, sk, kx, ky, kk, tx, ty, td, remap; } me;       // places: 256 = a cell; a: 1024 = a turn; hy: the horizon, 16 = a pixel
uint8_t buf[97], openMap[16], thingMap[16], pat[4], nEdges;       // the maps are 16 x 16 cells that wrap around, so walking on only needs one new row; only the passages are in them: crossings are always open, pillars never

__attribute__((optimize("Os"), noinline)) uint8_t hash(uint8_t x, uint8_t y, uint8_t k) { uint16_t h = (uint16_t)(x * 73) ^ (uint16_t)(y * 179) ^ (uint16_t)(k * 53) ^ me.level; h = (h ^ h >> 7) * 40503u; return h ^ h >> 11; }
__attribute__((optimize("Os"), noinline)) uint8_t isOpen(uint8_t x, uint8_t y)
{
  if (me.mode == 1) return me.td & 1 ? x == me.tx : y == me.ty;
  if ((me.sk && x == me.sx && y == me.sy) || (me.kk && x == me.kx && y == me.ky)) return 1;
  const uint8_t a = x & 1, b = y & 1; if (a && b) return 0; if (!a && !b) return 1;
  const uint8_t i = x >> 1, j = y >> 1, south = hash(i, j, 1) & 1; return a ? !south || hash(i, j, 2) < 70 : south || hash(i, j, 3) < 70;
}
__attribute__((optimize("Os"), noinline)) uint8_t thing(uint8_t x, uint8_t y)
{
  if (me.mode == 1) return 0; if (me.sk && x == me.sx && y == me.sy) return me.sk; if (me.kk && x == me.kx && y == me.ky) return me.kk;
  if (!((x ^ y) & 1) || !isOpen(x, y)) return 0;
  const uint8_t h = hash(x, y, 7); return h < 34 ? DOOR : h < 42 ? STAIRS_DOWN : h < 50 ? STAIRS_UP : h < 58 ? PORTAL : 0;
}
void gap()                                                       // waits until the TV has just shown the last row: what's drawn now isn't seen half done
{
  const uint8_t end = display.start_render + 192; uint8_t was = *(volatile uint8_t *)&display.scanLine;
  for (;;) { const uint8_t l = *(volatile uint8_t *)&display.scanLine; if (l >= end && was < end) return; was = l; }
}
const uint8_t bitOf[8] = { 1, 2, 4, 8, 16, 32, 64, 128 };
__attribute__((optimize("Os"), noinline)) void mapCell(uint8_t x, uint8_t y)
{
  if (!((x ^ y) & 1)) return; const uint8_t i = y & 15, b = bitOf[x >> 1 & 7]; openMap[i] &= ~b; thingMap[i] &= ~b;
  if (isOpen(x, y)) { openMap[i] |= b; if (thing(x, y)) thingMap[i] |= b; }
}
__attribute__((optimize("Os"), noinline)) void makeMap() { const uint8_t x = (me.x >> 8) - 8, y = (me.y >> 8) - 8; for (uint8_t i = 0; i < 16; i++) for (uint8_t k = 0; k < 16; k++) mapCell(x + k, y + i); }
__attribute__((optimize("Os"), noinline)) int16_t sine(uint16_t a)
{
  a &= 1023; const uint8_t neg = a >= 512; if (neg) a -= 512; if (a > 256) a = 512 - a;
  const uint8_t i = a >> 2, f = a & 3; int16_t v = pgm_read_word(&sinQ[i]); if (f) v += (int16_t)(pgm_read_word(&sinQ[i + 1]) - v) * f >> 2;
  return neg ? -v : v;
}

struct Hit { uint8_t cx, cy, side, kind, light; int16_t h, u; };        // kind: 0 nothing (dark), 1 a wall, 2.. a thing + 1; h: 16 = a pixel; u: 1024 = a cell
struct { uint8_t there, cx, cy, lift; int16_t h, u; } door;      // a door that's on its way up: we see what's behind it
int16_t ca, sa; uint8_t known;                                   // known: cast() may trust what it remembers about the last thing it saw
int16_t across(uint16_t d, int16_t r, uint16_t ar)               // d * r / ar, 4 times finer; 13 bits come out
{
  const uint8_t neg = r < 0; if (neg) r = -r; uint32_t n = (uint32_t)(uint16_t)r * (uint16_t)(d << 2); uint8_t c = 13;
  if ((n >> 16) >= (ar >> 3)) { if (n >= (uint32_t)ar << 13) return neg ? -8191 : 8191; }
  n <<= 3;                                                       // the upper half is what's left over, the lower half turns into the answer
  asm volatile("1: lsl %A[n]\n rol %B[n]\n rol %C[n]\n rol %D[n]\n cp %C[n], %A[d]\n cpc %D[n], %B[d]\n brcs 2f\n sub %C[n], %A[d]\n sbc %D[n], %B[d]\n inc %A[n]\n 2: dec %[c]\n brne 1b\n" : [n] "+&r"(n), [c] "+&r"(c) : [d] "r"(ar));
  const int16_t q = (uint16_t)n & 8191; return neg ? -q : q;
}
int16_t tall(uint16_t d, uint16_t ar)                            // how high a wall at distance d looks
{
  static uint16_t was[2], ks[2]; static uint8_t next; if (d < 21) d = 21; uint8_t i = d == was[0] ? 0 : 1; if (d != was[i]) { i = next; next ^= 1; was[i] = d; ks[i] = 1310720UL / d; } const uint16_t k = ks[i];
  const uint16_t h = (uint32_t)(ar << 2) * k >> 16; return h > 16000 ? 16000 : h;
}
void cast(uint8_t col, Hit &o)
{
  const int16_t q = (2 * (int16_t)col - 119) * 205, rx = ca - (int16_t)(((int32_t)sa * q >> 16) << 1), ry = sa + (int16_t)(((int32_t)ca * q >> 16) << 1);
  const uint16_t ax = rx < 0 ? -rx : rx, ay = ry < 0 ? -ry : ry; const uint8_t fx = me.x, fy = me.y, mx = me.x >> 8, my = me.y >> 8; const int8_t sx = rx < 0 ? -1 : 1, sy = ry < 0 ? -1 : 1;
  uint16_t dx = rx < 0 ? fx : 256 - fx, dy = ry < 0 ? fy : 256 - fy; const uint16_t farX = (uint32_t)(me.dark << 4) * ax >> 16, farY = (uint32_t)(me.dark << 4) * ay >> 16;      // how far the light reaches
  uint32_t a = (uint32_t)dx * ay, b = (uint32_t)dy * ax; const uint32_t da = (uint32_t)ay << 8, db = (uint32_t)ax << 8;
  uint8_t cx = mx, cy = my; o.kind = 0; o.h = 0; door.there = 0;
  for (;;)
  {
    if (((cx ^ cy) & 1) && (thingMap[cy & 15] & bitOf[cx >> 1 & 7]))
    {
      const uint8_t ew = cx & 1; const int8_t nx = cx - mx, ny = cy - my; int16_t d;      // it stands in the middle of its cell, across the passage
      if (ew) d = rx > 0 ? nx * 256 + 128 - fx : -nx * 256 - 128 + fx; else d = ry > 0 ? ny * 256 + 128 - fy : -ny * 256 - 128 + fy;
      if (d > 5 && (uint16_t)d <= (ew ? farX : farY))
      {
        const uint16_t ar = ew ? ax : ay; int16_t u = ew ? across(d, ry, ar) + (fy - ny * 256) * 4 : across(d, rx, ar) + (fx - nx * 256) * 4;
        if (u >= 0 && u < 1024)
        {
          if (ew ? rx < 0 : ry > 0) u = 1023 - u;
          static uint8_t kx, ky, kk; if (kx != cx || ky != cy || !known) { known = 1; kx = cx; ky = cy; kk = thing(cx, cy); }
          const uint8_t k = kk; const int16_t t = tall(d, ar); uint8_t lift = 0;
          if (k == DOOR && d < 397) { const uint16_t e = (uint32_t)(uint16_t)(397 - d) * 270 >> 8; lift = e > 255 ? 255 : e; }
          if (lift) { if (lift < 248) { door.there = 1; door.cx = cx; door.cy = cy; door.lift = lift; door.h = t; door.u = u; } }
          else { o.kind = k + 1; o.side = 2; o.cx = cx; o.cy = cy; o.h = t; o.u = u; return; }
        }
      }
    }
    uint16_t d; uint8_t side;
    if (a < b) { d = dx; dx += 256; a += da; cx += sx; side = 0; if (d > farX) return; } else { d = dy; dy += 256; b += db; cy += sy; side = 1; if (d > farY) return; }
    if ((cx ^ cy) & 1) { if (openMap[cy & 15] & bitOf[cx >> 1 & 7]) continue; } else if (!(cx & 1)) continue;
    const uint16_t ar = side ? ay : ax; o.kind = 1; o.side = side; o.cx = cx; o.cy = cy; o.h = tall(d, ar);
    int16_t u = (side ? across(d, rx, ar) + fx * 4 : across(d, ry, ar) + fy * 4) & 1023; if (side ? ry > 0 : rx < 0) u = 1023 - u;
    o.u = u; return;
  }
}

static union { struct { int16_t h, u; uint8_t line; } lifted[8]; uint8_t edges[28 + 8]; };
#define floorAt (edges + 28)
      // never both: there are no doors on the stairs
uint8_t liftedOnes; struct { int16_t h, mid; int8_t n; uint8_t b, tops[8]; } fast;                          // a portal straight ahead: its middle is drawn by vortex()
// ---------- one column: 'buf' only gets a mark where white starts and where it stops ----------
uint8_t bit, last;                                               // which pixel of the byte; how far down this column is done
inline uint8_t row(int16_t y) { y += 7; if (y < 0) return 0; if (y >= 96 * 16) return 96; return y >> 4; }         // the first pixel at or below this height
inline void flip(uint8_t y) { buf[y] ^= bit; }
inline void run(uint8_t a, uint8_t b) { if (a < last) a = last; if (a < b) { flip(a); flip(b); last = b; } }        // white from a to b; always further down than the one before
inline int16_t at(int16_t top, uint16_t h, uint8_t v) { return top + (int16_t)((uint8_t)(h >> 8) * v + ((uint16_t)((uint8_t)h * v) >> 8)); }     // v: 256 = the wall's height
void shadeAs(uint8_t l) { const uint8_t *p = shade + l * 4, m = bit; for (uint8_t i = 0; i < 4; i++) if (pgm_read_byte(p++) & m) pat[i] |= m; }

uint8_t j0, j1, wasKind, wasX, wasY, wasSide;                    // the column to the left: which bricks, which wall
void wallColumn(const Hit &w)
{
  const int16_t top = me.hy - (w.h >> 1); const uint8_t a = row(top), b = row(top + w.h), white = me.wall == 1 || me.wall == 4;
  const uint8_t same = wasKind == 1 && wasX == w.cx && wasY == w.cy && wasSide == w.side, corner = wasKind && !same && (wasKind != 1 || wasSide != w.side);
  uint8_t n, c0, c1;
  if (me.wall == 3) { n = 1; c0 = c1 = (uint16_t)w.u * 5 >> 10; }
  else if (me.wall == 2 || me.wall == 4) { n = 3; const uint16_t q = ((uint16_t)w.u * 3) >> 1; c0 = (q >> 8) >> 2; c1 = ((q + 512) >> 8) >> 2; }
  else { n = 6; const uint16_t q = (uint16_t)w.u * 3; c0 = (q >> 8) >> 2; c1 = ((q + 512) >> 8) >> 2; }
  const uint8_t even = same && c0 != j0, odd = same && c1 != j1; j0 = c0; j1 = c1;
  if (a >= b) return; last = a;
  if (white) { if (corner || !w.light) return; if (w.light > 15) { pat[0] |= bit; pat[1] |= bit; pat[2] |= bit; pat[3] |= bit; } else shadeAs(w.light); flip(a); flip(b); }      // now 'white' below means black
  else if (corner) { run(a, b); return; }
  if (a) run(a, a + 1);
  if (w.h >= 305)
  {
    if (n == 1) { if (even) run(a, b); else { uint8_t q = row(at(top, w.h, 31)); if (q > a && q < b) run(q, q + 1); q = row(at(top, w.h, 225)); if (q > a && q < b) run(q, q + 1); } }
    else
    {
      const uint16_t step = n == 6 ? (uint32_t)(uint16_t)w.h * 10923 >> 16 : (uint32_t)(uint16_t)w.h * 21845 >> 16; int16_t y = top; uint8_t from = a;
      for (uint8_t i = 1; ; i++) { y += step; const uint8_t to = i == n ? b : row(y); if (i & 1 ? even : odd) run(from, to); if (i == n || to >= b) break; if (to > a) run(to, to + 1); from = to; }
    }
  }
  if (b < 96) run(b - 1, b);
}
__attribute__((optimize("Os"), noinline)) void doorColumn(int16_t h, int16_t u, uint8_t line)
{
  const int16_t top = me.hy - (h >> 1); const uint8_t a = row(top), b = row(top + h); last = 0;
  if (line || u < 51 || u > 973) { run(a, b); return; }
#define BAR(p, q) run(row(at(top, h, p)), row(at(top, h, q)));
  BAR(0, 10) BAR(51, 69) if (u > 752 && u < 845) BAR(122, 145) BAR(184, 202)
}
const uint8_t c64 = 64;
#define STEP "lpm %[g], Z\n add %[g], %[spin]\n eor %[was], %[g]\n sbrs %[was], 7\n rjmp 2f\n ld __tmp_reg__, X\n eor __tmp_reg__, %[t]\n st X, __tmp_reg__\n 2: add r26, %A[d]\n adc r27, %B[d]\n mov %[was], %[g]\n dec %[n]\n brne 1b\n"
void swirl(int16_t h, uint16_t ax, uint8_t left, int16_t mid, uint8_t y1, uint8_t b)      // the portal's column: from its middle up, and from its middle down
{
  static int16_t was; static uint16_t step; if (h < 132) return; if (h != was) { was = h; step = 506415UL / (uint16_t)h; }
  uint8_t x = (uint32_t)ax * 145 >> 10; if (x > 63) x = 63;
  for (uint8_t down = 0; down < 2; down++)
  {
    int16_t m = (mid + 7) >> 4; if (down) { if (m < y1) m = y1; if (m >= b) continue; } else { if (m > b) m = b; if (m <= y1) continue; }
    const int16_t off = down ? m * 16 + 8 - mid : mid - (m * 16 - 8), d = down ? 1 : -1; const uint16_t from = off <= 0 ? 0 : (uint32_t)(uint16_t)off * step >> 4;
    uint8_t f = from, yi = from >> 8, n = down ? b - m : m - y1, was = 0, g; uint8_t *p = buf + m; const uint8_t t = bit, rows = (down != 0) != (left != 0), spin = (left ? 0 : 128) + (rows ? 0 : 64) - me.clock;
    if (!rows) { const uint8_t *z = swirlP + x * 64 + yi; asm volatile("1: lpm %[g], Z\n add %[f], %A[s]\n adc r30, %B[s]\n add %[g], %[spin]\n eor %[was], %[g]\n sbrs %[was], 7\n rjmp 2f\n ld __tmp_reg__, X\n eor __tmp_reg__, %[t]\n st X, __tmp_reg__\n 2: add r26, %A[d]\n adc r27, %B[d]\n mov %[was], %[g]\n dec %[n]\n brne 1b\n"
      : [g] "=&r"(g), [f] "+&r"(f), [was] "+&r"(was), [n] "+&r"(n), "+&z"(z), "+&x"(p) : [s] "r"(step), [spin] "r"(spin), [t] "r"(t), [d] "r"(d)); }
    else asm volatile("1: mul %[y], %[c]\n movw r30, r0\n add r30, %[x]\n add r31, %[hi]\n add %[f], %A[s]\n adc %[y], %B[s]\n " STEP " clr r1\n"
      : [g] "=&r"(g), [f] "+&r"(f), [y] "+&r"(yi), [was] "+&r"(was), [n] "+&r"(n), "+&x"(p) : [s] "r"(step), [spin] "r"(spin), [t] "r"(t), [d] "r"(d), [x] "r"(x), [c] "r"(c64), [hi] "r"((uint8_t)((uint16_t)swirlP >> 8)) : "r30", "r31");
    if (was & 128) *p ^= t;
  }
}
// The middle of a portal that's straight ahead, row by row, 4 quarters at once: turned halfway around the swirl is the same with black and white swapped
#define VP(a, b) "lpm %[g], Z\n add %[f], %A[s]\n adc r30, %B[s]\n add %[g], %[spin]\n bst %[g], 7\n bld %[v], " #a "\n bld %[w], " #b "\n"
#define VQ(a, b) "mul %[x], %[c]\n movw r30, r0\n or r30, %[y]\n add r31, %[hi]\n lpm %[g], Z\n add %[f], %A[s]\n adc %[x], %B[s]\n add %[g], %[spin]\n bst %[g], 7\n bld %[v], " #a "\n bld %[w], " #b "\n"
#define VALL(V) V(7, 0) V(6, 1) V(5, 2) V(4, 3) V(3, 4) V(2, 5) V(1, 6) V(0, 7)
#define VHALF(V) V(3, 4) V(2, 5) V(1, 6) V(0, 7)
void vortex()
{
  const uint16_t sx = 595782UL / (uint16_t)fast.h, sy = 506415UL / (uint16_t)fast.h; const uint8_t hi = (uint16_t)swirlP >> 8, m = fast.mid, n = fast.n; uint16_t yt = sy >> 1;
  uint8_t *lo = display.screen + m * 15 + 7, *up = lo - 15; int8_t nu = n; gap();
  for (uint8_t r = 0; r < 96; r++, lo += 15, up -= 15, yt += sy)
  {
    const uint8_t below = m + r < fast.b; while (nu >= 0 && (int8_t)(m - 1 - r) < (int8_t)fast.tops[nu]) nu--; if (!below && nu < 0) return;
    const uint8_t y = yt >> 8; if (y > 63) return;
    { const uint8_t *z = swirlP + y * 64 + (sx >> 9); uint8_t f = sx >> 1, g, v = 0, w = 0; const uint8_t spin = (inverse & 128) - me.clock;
      asm volatile(VHALF(VP) : [g] "=&r"(g), [f] "+&r"(f), [v] "+&r"(v), [w] "+&r"(w), "+&z"(z) : [s] "r"(sx), [spin] "r"(spin));
      if (below) *lo = (*lo & 240) | (v ^ 15); if (nu >= 0) *up = (*up & 15) | w;
      for (uint8_t k = 1; k <= n; k++) { asm volatile(VALL(VP) : [g] "=&r"(g), [f] "+&r"(f), [v] "=&r"(v), [w] "=&r"(w), "+&z"(z) : [s] "r"(sx), [spin] "r"(spin)); if (below) lo[k] = ~v; if ((int8_t)k <= nu) up[-k] = w; } }
    { uint8_t x = sx >> 9, f = sx >> 1, g, v = 0, w = 0; const uint8_t spin = 64 + (inverse & 128) - me.clock;
      asm volatile(VHALF(VQ) "clr r1\n" : [g] "=&r"(g), [f] "+&r"(f), [x] "+&r"(x), [v] "+&r"(v), [w] "+&r"(w) : [s] "r"(sx), [spin] "r"(spin), [y] "r"(y), [c] "r"(c64), [hi] "r"(hi) : "r30", "r31");
      if (nu >= 0) *up = (*up & 240) | (v ^ 15); if (below) *lo = (*lo & 15) | w;
      for (uint8_t k = 1; k <= n; k++) { asm volatile(VALL(VQ) "clr r1\n" : [g] "=&r"(g), [f] "+&r"(f), [x] "+&r"(x), [v] "=&r"(v), [w] "=&r"(w) : [s] "r"(sx), [spin] "r"(spin), [y] "r"(y), [c] "r"(c64), [hi] "r"(hi) : "r30", "r31"); if ((int8_t)k <= nu) up[k] = ~v; if (below) lo[-k] = w; } }
  }
}
__attribute__((optimize("Os"), noinline)) void straightAhead()                                             // is there a portal right in front of us? Then which bytes and rows can vortex() do?
{
  fast.n = -1; if ((uint8_t)me.a || me.mode) return; Hit w; cast(60, w); if (w.kind != PORTAL + 1 || door.there || w.h < 320) return;
  const int16_t top = me.hy - (w.h >> 1); const uint8_t half = (uint32_t)(uint16_t)w.h * 26 >> 10; if (half < 5) return;      // 0.4 of the height, in pixels
  fast.h = w.h; fast.mid = (at(top, w.h, 133) + 8) >> 4; fast.b = row(top + w.h); const uint16_t per = 16384UL / (uint16_t)w.h;                    // ax for a pixel
  for (uint8_t k = 0; k < 8 && 8 * k + 5 <= half; k++) { uint8_t i = (uint16_t)(per * (8 * k + 4)) >> 4; if (i > 25) i = 25; fast.tops[k] = row(at(top, w.h, pgm_read_byte(&arch0[i]))); fast.n = k; }
}
uint8_t fastTo;                                                  // in a byte that vortex() finishes: where it begins
__attribute__((optimize("Os"), noinline)) void archColumn(uint8_t kind, int16_t h, int16_t u, uint8_t edge)
{
  const int16_t top = me.hy - (h >> 1); const uint8_t a = row(top), b = row(top + h); const int16_t x = u - 512; const uint16_t ax = x < 0 ? -x : x; uint8_t i = ax >> 4; if (i > 31) i = 31; last = 0;
  if (ax >= 410) { if (ax > 1000 || edge) run(a, b); else if (ax < 456) { run(a, row(at(top, h, pgm_read_byte(&arch2[i])))); run(row(at(top, h, pgm_read_byte(&arch1[i]))), b); } else { run(a, row(at(top, h, pgm_read_byte(&arch2[i])))); for (uint8_t v = 32; v; v += 32) { const uint8_t q = row(at(top, h, v)); if (q < b && q > a) run(q, q + 1); } } return; }
  const uint8_t y1 = row(at(top, h, pgm_read_byte(&arch0[i])));
  run(a, row(at(top, h, pgm_read_byte(&arch2[i])))); run(row(at(top, h, pgm_read_byte(&arch1[i]))), y1); last = y1;
  if (kind == STAIRS_DOWN) { for (uint8_t t = 0; t < TREADS; t += 2) if (ax < ((uint16_t)(pgm_read_byte(&treads[t]) - 128) * 23 >> 3) + 44) run(row(at(top, h, pgm_read_byte(&treads[t]))), row(at(top, h, pgm_read_byte(&treads[t + 1])))); }
  else if (kind == STAIRS_UP) { uint8_t n = ax < 205 ? 9 : 1 + (409 - ax) / 26, v = 228 - (n - 1) * 28; if (n > 9) { n = 9; v = 4; } for (; n; n--, v += 28) run(row(at(top, h, v)), row(at(top, h, v + 13))); }
  else { int16_t mid = at(top, h, 133); uint8_t to = b; if (fast.n >= 0) { mid = fast.mid * 16; if (fastTo < b) to = fastTo; } if (y1 < to) swirl(h, ax, x < 0, mid, y1, to); }
}
void column(uint8_t k, const Hit &w, uint8_t doorThere, int16_t dh, int16_t du)      // k: 0..7 in the byte
{
  static uint8_t pl, dl, wasDoor;
  if (w.kind == 1) wallColumn(w);
  else if (w.kind)
  {
    if (me.wall == 1 || me.wall == 4) for (uint8_t i = 0; i < 4; i++) pat[i] |= bit;
    if (w.kind == DOOR + 1) { const uint8_t p = (uint16_t)w.u * 5 >> 10; doorColumn(w.h, w.u, wasKind == w.kind && p != pl); pl = p; } else archColumn(w.kind - 1, w.h, w.u, wasKind != w.kind);
  }
  if (me.mode == 1) floorAt[k] = row(me.hy - (w.h >> 1) + w.h);
  if (doorThere) { const uint8_t p = (uint16_t)du * 5 >> 10; liftedOnes |= bit; lifted[k].h = dh; lifted[k].u = du; lifted[k].line = wasDoor && p != dl; dl = p; }
  wasDoor = doorThere; wasKind = w.kind; wasX = w.cx; wasY = w.cy; wasSide = w.side;
}
void liftedByte()                                                // a door going up, over what's behind it
{
  uint8_t a[8], b[8], A = 0, Z = 96, lines = 0; bit = 128;
  for (uint8_t k = 0; k < 8; k++, bit >>= 1) if (liftedOnes & bit)
  {
    const int16_t h = lifted[k].h, u = lifted[k].u; int16_t top = me.hy - (h >> 1); a[k] = row(top); top -= at(0, h, door.lift); b[k] = row(top + h); if (b[k] < a[k]) b[k] = a[k];
    if (a[k] > A) A = a[k]; if (b[k] < Z) Z = b[k]; if (lifted[k].line || u < 51 || u > 973) lines |= bit;
  }
  if (Z < A) Z = A; const uint8_t c = ~liftedOnes; uint8_t *p = buf + A; for (uint8_t y = Z - A; y; y--) { *p = (*p & c) | lines; p++; }
  bit = 128;
  for (uint8_t k = 0; k < 8; k++, bit >>= 1) if (liftedOnes & bit)
  {
    const uint8_t m = bit, l = lines & m, e = b[k]; uint8_t y = a[k];
    for (; y < e; y++) { if (y == A) y = Z; if (y >= e) break; if (l) buf[y] |= m; else buf[y] &= ~m; }
    if (l || e == a[k]) continue; if (e < 96) buf[e - 1] |= m;
    const int16_t h = lifted[k].h, u = lifted[k].u, top = me.hy - (h >> 1) - at(0, h, door.lift);
#define BAR2(q, r) { uint8_t f = row(at(top, h, q)), g = row(at(top, h, r)); if (f < a[k]) f = a[k]; for (uint8_t *z = buf + f; f < g; f++) *z++ |= m; }
    BAR2(0, 10) BAR2(51, 69) BAR2(184, 202) if (u > 752 && u < 845) BAR2(122, 145)
  }
}
// 8 pixels at once for two quarters: v from left to right, w the same mirrored
#define PX(a, b) "lpm %[g], Z+\n add %[g], %[s]\n bst %[g], 7\n bld %[v], " #a "\n bld %[w], " #b "\n"
#define PY(a, b) "lpm %[g], Z\n subi r30, 0xC4\n sbci r31, 0xFF\n add %[g], %[s]\n bst %[g], 7\n bld %[v], " #a "\n bld %[w], " #b "\n"
inline void eight(const uint8_t *&z, uint8_t s, uint8_t &v, uint8_t &w) { uint8_t g, a, b; asm volatile(PX(7, 0) PX(6, 1) PX(5, 2) PX(4, 3) PX(3, 4) PX(2, 5) PX(1, 6) PX(0, 7) : [g] "=&r"(g), [v] "=&r"(a), [w] "=&r"(b), "+&z"(z) : [s] "r"(s)); v = ~a; w = ~b; }
inline void four(const uint8_t *&z, uint8_t s, uint8_t &v, uint8_t &w) { uint8_t g, a = 0xF0, b = 0x0F; asm volatile(PX(3, 4) PX(2, 5) PX(1, 6) PX(0, 7) : [g] "=&r"(g), [v] "+&d"(a), [w] "+&d"(b), "+&z"(z) : [s] "r"(s)); v = ~a; w = ~b; }
inline void eightQ(const uint8_t *&z, uint8_t s, uint8_t &v, uint8_t &w) { uint8_t g, a, b; asm volatile(PY(7, 0) PY(6, 1) PY(5, 2) PY(4, 3) PY(3, 4) PY(2, 5) PY(1, 6) PY(0, 7) : [g] "=&r"(g), [v] "=&r"(a), [w] "=&r"(b), "+&z"(z) : [s] "r"(s)); v = ~a; w = ~b; }
inline void fourQ(const uint8_t *&z, uint8_t s, uint8_t &v, uint8_t &w) { uint8_t g, a = 0xF0, b = 0x0F; asm volatile(PY(3, 4) PY(2, 5) PY(1, 6) PY(0, 7) : [g] "=&r"(g), [v] "+&d"(a), [w] "+&d"(b), "+&z"(z) : [s] "r"(s)); v = ~a; w = ~b; }
__attribute__((optimize("Os"), noinline)) uint8_t firsts(uint8_t n, uint8_t at) { return n <= at ? 0 : n - at >= 8 ? 255 : ~(255 >> (n - at)); }      // the pixels of the 8 from 'at' that are among the first n
__attribute__((optimize("Os"), noinline)) uint8_t mirror(uint8_t v) { v = v >> 4 | v << 4; v = (v & 0xCC) >> 2 | (v & 0x33) << 2; return (v & 0xAA) >> 1 | (v & 0x55) << 1; }
void tunnel(uint16_t R)                                                    // through the portal: the swirl grows over the picture that's there, and a black hole ends it
{
  const uint8_t s = me.t * 5 + (inverse & 128); const uint16_t hole = me.t > 230 ? (uint16_t)(me.t - 230) * 6 : 0;      // twice the radius, as R
  const uint32_t rr = (uint32_t)R * R, ro = (uint32_t)(R + 4) * (R + 4), rh = (uint32_t)hole * hole; uint8_t wi = 60, wo = 60, wh = 60;
  const uint8_t *P = tunP; uint8_t *lo = display.screen + 48 * 15 + 7, *up = display.screen + 47 * 15 + 7;
  gap();
  for (uint8_t r = 0; r < 48; r++, lo += 15, up -= 15)
  {
    const uint16_t yy = (2 * r + 1) * (2 * r + 1);
    while (wi && yy + (uint32_t)((2 * wi - 1) * (2 * wi - 1)) > rr) wi--; while (wo && yy + (uint32_t)((2 * wo - 1) * (2 * wo - 1)) >= ro) wo--; while (wh && yy + (uint32_t)((2 * wh - 1) * (2 * wh - 1)) >= rh) wh--;
    if (!wo) return; const uint8_t *Q = tunP + r; const uint8_t plain = wi == 60 && !wh; uint8_t a, b, c, d;
    if (plain)
    {
      four(P, s, a, b); fourQ(Q, s, c, d); *lo = (a & 15) | (d & 240); *up = (c & 15) | (b & 240);
      uint8_t *r1 = lo + 1, *l1 = lo, *r2 = up + 1, *l2 = up; for (uint8_t k = 7; k; k--) { eight(P, s, a, b); eightQ(Q, s, c, d); *r1++ = a; *--l2 = b; *r2++ = c; *--l1 = d; }
      continue;
    }
    for (uint8_t k = 0; k < 8; k++)
    {
      if (k) { eight(P, s, a, b); eightQ(Q, s, c, d); } else { four(P, s, a, b); fourQ(Q, s, c, d); }      // a: below right, b: above left, c: above right, d: below left
      if (!plain)
      {
        uint8_t in, out, no; if (k) { const uint8_t at = k * 8 - 4; in = firsts(wi, at); out = firsts(wo, at); no = firsts(wh, at); } else { in = firsts(wi, 0) >> 4; out = firsts(wo, 0) >> 4; no = firsts(wh, 0) >> 4; }
        uint8_t ring = out & ~in, hole = inverse & no; in &= ~no; ring = (ring & ~inverse) | hole; a = (a & in) | ring; c = (c & in) | ring; const uint8_t ir = mirror(in), rg = mirror(ring), om = mirror(out); b = (b & ir) | rg; d = (d & ir) | rg;
        lo[k] = (lo[k] & ~out) | a; up[k] = (up[k] & ~out) | c; lo[-k] = (lo[-k] & ~om) | d; up[-k] = (up[-k] & ~om) | b;
      }
      else if (k) { lo[k] = a; up[k] = c; lo[-k] = d; up[-k] = b; }
      else { *lo = (a & 15) | (d & 240); *up = (c & 15) | (b & 240); }
    }
  }
}
__attribute__((optimize("Os"), noinline)) void otherHalf(uint8_t bx) { uint8_t *a = display.screen + bx; const uint8_t d = 14 - 2 * bx; for (uint8_t y = 96; y; y--, a += 15) a[d] = mirror(*a); }
void finish(uint8_t bx, uint8_t lift)                              // the sweep down: marks turn into white, and the byte column goes to the screen
{
  uint8_t *p = display.screen + bx, *q = buf; const uint8_t white = me.wall == 1 || me.wall == 4, slow = liftedOnes || me.mode == 1; uint8_t v = 0;
  const int8_t far = bx < 7 ? 7 - bx : bx - 7;
  if (far <= fast.n)
  {
    const uint8_t a = fast.tops[far]; for (uint8_t y = 0; y < 96; y++, p += 15) { if (y == a) { v = 0; memset(q, 0, fast.b - a); p += (fast.b - a) * 15; q += fast.b - a; y = fast.b; if (y > 95) break; } v ^= *q; *q++ = 0; *p = v ^ inverse; }
  }
  else if (slow)
  {
    for (uint8_t y = 0; y < 96; y++) { v ^= *q; *q++ = white ? v & pat[y & 3] : v; }
    if (me.mode == 1)
    {
      for (uint8_t e = 0; e + 1 < nEdges; e += 2)                // every step is a rectangle, as wide as the passage is at its far edge: that's what makes them steps
      {
        uint8_t y = edges[e], m = 0, t = 128; const uint8_t to = edges[e + 1]; for (uint8_t k = 0; k < 8; k++, t >>= 1) if (floorAt[k] <= y + 1) m |= t;
        if (m) for (uint8_t *z = buf + y; y < to; y++) *z++ |= m;
      }
    }
    if (liftedOnes) { door.lift = lift; liftedByte(); }
    q = buf; for (uint8_t y = 96; y; y--, p += 15) { *p = *q ^ inverse; *q++ = 0; }
  }
  else
  {
    uint8_t n = 24, t; const uint8_t p0 = white ? pat[0] : 255, p1 = white ? pat[1] : 255, p2 = white ? pat[2] : 255, p3 = white ? pat[3] : 255;
#define ROW(m, d) "ld %[t], X\n eor %[v], %[t]\n st X+, r1\n mov %[t], %[v]\n and %[t], %[" #m "]\n eor %[t], %[i]\n std Z+" #d ", %[t]\n"
    asm volatile("1: " ROW(p0, 0) ROW(p1, 15) ROW(p2, 30) ROW(p3, 45) "adiw r30, 60\n dec %[n]\n brne 1b\n" : [t] "=&r"(t), [v] "+&r"(v), [n] "+&r"(n), "+&x"(q), "+&z"(p) : [p0] "r"(p0), [p1] "r"(p1), [p2] "r"(p2), [p3] "r"(p3), [i] "r"(inverse));
  }
  if (me.mode == 1 && bx < 7) otherHalf(bx);      // on the stairs the right half is the left one mirrored: half the work, and both sides change at once
  buf[96] = 0; pat[0] = pat[1] = pat[2] = pat[3] = 0; liftedOnes = 0;
}
int8_t lightOf(const Hit &w) { if (me.wall != 1 && me.wall != 4) return 16; if (w.h < 170) return 0; const int8_t l = 18 - 3328 / (uint16_t)w.h - (w.side ? 4 : 0); return l < 0 ? 0 : l > 16 ? 16 : l; }
void view()
{
  if (me.remap) known = 0;
  if (me.mode == 2) { tunnel(68 + ((uint32_t)me.t * me.t * 180 >> 16)); return; }
  ca = sine(me.a + 256); sa = sine(me.a); straightAhead(); wasKind = 0; nEdges = 0;
  if (me.mode == 1)                                              // the treads across the floor
  {
    const uint16_t along = me.td & 1 ? me.y : me.x; uint8_t on = 0;
    for (uint8_t y = row(me.hy) + 4; y <= 96; y++)
    {
      uint8_t l = 0; if (y < 96) { const uint16_t z = 54613u / (uint16_t)(y * 16 + 8 - me.hy) * 3; if (z < 896 && z < me.dark) l = !((uint8_t)((me.td < 2 ? along : -along) + z) & 32); }
      if (l != on && nEdges < 28) { edges[nEdges++] = y; on = l; }
    }
  }
  Hit A, B, M; uint8_t dA, dB, lift = 0; int16_t hA, uA, hB, uB;
  cast(0, A); A.light = lightOf(A); dA = door.there; hA = door.h; uA = door.u; if (dA) lift = door.lift;
  for (uint8_t bx = 0, n = me.mode == 1 ? 8 : 15; bx < n; bx++)
  {
    bit = 128; { const int8_t far = bx < 7 ? 7 - bx : bx - 7; fastTo = far <= fast.n ? fast.tops[far] : 255; }
    for (uint8_t half = 0; half < 8; half += 4)
    {
      const uint8_t col = bx * 8 + half;
      cast(col + 4, B); B.light = lightOf(B); dB = door.there; hB = door.h; uB = door.u; if (dB) lift = door.lift;
      column(half, A, dA, hA, uA); bit >>= 1;
      const uint8_t same = A.kind == B.kind && dA == dB && (!A.kind || (A.cx == B.cx && A.cy == B.cy && A.side == B.side));
      if (same)
      {
        const int16_t h4 = (B.h - A.h) >> 2, u4 = (B.u - A.u) >> 2, dh = (hB - hA) >> 2, du = (uB - uA) >> 2; M = A; int16_t eh = hA, eu = uA;
        for (uint8_t k = 1; k < 4; k++, bit >>= 1) { M.h += h4; M.u += u4; if (k == 2) M.light = B.light; if (dA) { eh += dh; eu += du; } column(half + k, M, dA, eh, eu); }
      }
      else for (uint8_t k = 1; k < 4; k++, bit >>= 1) { cast(col + k, M); M.light = lightOf(M); if (door.there) lift = door.lift; column(half + k, M, door.there, door.h, door.u); }
      A = B; dA = dB; hA = hB; uA = uB;
    }
    finish(bx, lift);
  }
  if (fast.n >= 0) vortex();
}
#pragma GCC reset_options
#endif
