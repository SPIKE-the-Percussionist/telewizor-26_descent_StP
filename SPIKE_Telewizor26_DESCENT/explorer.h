//  The explorer: wanders by itself, forever. A gate makes something happen right ahead; CV is the walking speed. Everything moves by time (video frames).
#pragma GCC optimize("Os")
uint8_t cx, cy, dir, turning, back2, flash;                      // the crossing we come from, which way we look; turning: 0 no, 1 right, 2 left; back2: all the way around
uint16_t p, t16, from, bob, spin16;                              // p: how far from the crossing (8192 = a cell, the next one is 2 away); t16: how far through a turn, stairs or a portal
int8_t dx(uint8_t d) { return d == 0 ? 1 : d == 2 ? -1 : 0; }
int8_t dy(uint8_t d) { return dx((d - 1) & 3); }
void otherWalls() { me.wall += 1 + rndN(4); if (me.wall > 4) me.wall -= 5; }
void sentDone(uint8_t keep)                                      // what a gate put there is behind us (then its passage stays open), or it's taken away again
{
  const uint8_t ox = me.kx, oy = me.ky, ok = me.kk, x = me.sx, y = me.sy; if (!me.sk) return;
  if (keep) { me.kx = x; me.ky = y; me.kk = me.sk; } me.sk = 0; if (ok) mapCell(ox, oy); mapCell(x, y); me.remap = 1;
}
uint8_t sentAhead() { return me.sk && me.sx == (uint8_t)(cx + dx(dir)) && me.sy == (uint8_t)(cy + dy(dir)); }
void face(uint8_t d) { const uint8_t q = (d - dir) & 3; dir = d; if (!q) return; turning = q == 3 ? 2 : 1; back2 = q == 2; t16 = 0; from = me.a; }
void arrive()                                                    // in the middle of a crossing: which way now?
{
  if (sentAhead()) return;
  uint8_t w[4], n = 0, ahead = 0; for (uint8_t d = 0; d < 4; d++) if (d != ((dir + 2) & 3) && isOpen(cx + dx(d), cy + dy(d))) { w[n++] = d; if (d == dir) ahead = 1; }
  if (!n) face((dir + 2) & 3); else if (!ahead || rnd8() >= 115) face(w[rndN(n)]);
}
void place() { me.x = (cx << 8) + 128 + dx(dir) * (int16_t)(p >> 5); me.y = (cy << 8) + 128 + dy(dir) * (int16_t)(p >> 5); }
void newLevel()
{
  memset(display.screen, inverse, 1440); me.level = (uint16_t)rnd8() << 8 | rnd8(); cx = rnd8() & 254; cy = rnd8() & 254; me.sk = me.kk = me.mode = turning = 0; p = me.dark = 0; me.remap = 1; otherWalls();
  uint8_t best = 255; for (uint8_t d = 0; d < 4; d++) if (isOpen(cx + dx(d), cy + dy(d))) { if (!thing(cx + dx(d), cy + dy(d))) { best = d; break; } if (best > 3) best = d; }
  dir = best & 3; me.a = dir << 8; place(); makeMap();
}
void walk(uint8_t el)                                            // el video frames went by
{
  const uint16_t step = ((273 + 70 * cv) >> 2) * el; const uint8_t ox = me.x >> 8, oy = me.y >> 8; uint32_t go = t16;
  spin16 += 1966 * el; me.clock = spin16 >> 8; if (me.dark < 1792) me.dark += 38 * el; if (me.dark > 1792) me.dark = 1792;
  if (turning)
  {
    go += (uint32_t)step * (back2 ? 9 : 10) + 393 * el;
    if (go > 65535) { turning = 0; me.a = dir << 8; } else { t16 = go; const uint16_t q = t16 >> 8, e = (uint32_t)(q * q) * (768 - 2 * q) >> (back2 ? 15 : 16); me.a = turning == 1 ? from + e : from - e; }
    return;
  }
  if (me.mode == 2) { go += (uint32_t)step * 7 / 4 + 393 * el; if (go > 65535) newLevel(); else { t16 = go; me.t = t16 >> 8; } return; }
  p += step; bob += step * 9; int16_t pitch = 0;
  if (me.mode == 1)
  {
    go += (uint32_t)step * 8 / 5; if (go > 65535) { newLevel(); go = 0; }
    else
    {
      t16 = go; const uint16_t left = 65535 - t16; uint16_t k = 416; if (t16 < 13107) k = (uint32_t)t16 * 2080 >> 16; else if (left < 7646) k = 125 + ((uint32_t)left * 2496 >> 16);
      pitch = me.sk == STAIRS_DOWN ? k : -k; if (left < 13107) { const uint16_t d = (uint32_t)left * 7680 >> 16; if (d < me.dark) me.dark = d; }
    }
  }
  else
  {
    const uint8_t ax = cx + dx(dir), ay = cy + dy(dir), k = p > 4096 && p < 6144 ? thing(ax, ay) : 0;
    if (k >= STAIRS_DOWN)
    {
      t16 = 0; me.t = 0;
      if (k == PORTAL) me.mode = 2; else { me.mode = 1; me.tx = cx; me.ty = cy; me.td = dir; me.sk = k; me.remap = 1; makeMap(); }      // on the stairs there's only one long passage; sk remembers up or down
    }
    else if (p >= 16384) { p -= 16384; if (sentAhead()) sentDone(1); cx += 2 * dx(dir); cy += 2 * dy(dir); arrive(); if (turning) p = 0; }
  }
  place(); me.hy = 768 + pitch + ((sine(bob >> 6) >> 5) * 21 >> 7);
  const uint8_t nx = me.x >> 8, ny = me.y >> 8;                  // into another cell: the map gets one new row
  if (nx != ox || ny != oy) { if (nx != ox) { const uint8_t x = (uint8_t)(nx - ox) == 1 ? nx + 7 : nx - 8; for (uint8_t i = 0; i < 16; i++) mapCell(x, ny - 8 + i); } else { const uint8_t y = (uint8_t)(ny - oy) == 1 ? ny + 7 : ny - 8; for (uint8_t i = 0; i < 16; i++) mapCell(nx - 8 + i, y); } }
}
const uint8_t happens[7] PROGMEM = { 0, 0, DOOR, STAIRS_DOWN, STAIRS_UP, PORTAL, PORTAL };
void gate()
{
  if (me.mode) return; const uint8_t in = sentAhead(), kind = pgm_read_byte(&happens[turning ? 2 + rndN(5) : rndN(7)]); flash = 4;       // something always happens
  sentDone(in);                                                  // the passage we're in must not close
  if (!kind) { if (!turning) { cx += 2 * dx(dir); cy += 2 * dy(dir); p = 16384 - p; face((dir + 2) & 3); } return; }      // turn around on the spot
  const int8_t n = !turning && p > 2457 ? 3 : 1; me.sx = cx + n * dx(dir); me.sy = cy + n * dy(dir); me.sk = kind; mapCell(me.sx, me.sy); me.remap = 1;
}
#pragma GCC reset_options
