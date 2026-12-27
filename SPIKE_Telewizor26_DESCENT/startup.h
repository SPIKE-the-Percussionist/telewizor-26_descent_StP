//  The opening (about 6 s, MENU skips it): pandemoNOIZium's imp walks into the dungeon's portal, the skull on top bites, the name comes, and we're pulled in after him.
//  Drawn in strips of 6 rows in 'buf', so nothing flickers.
#ifndef STARTUP_H
#define STARTUP_H
#pragma GCC optimize("Os")
const uint8_t RAZ[72] PROGMEM = {0x3F,0xCF,0xEF,0xC7,0xF8,0xFC,0xFE,0xC1,0x70,0xBF,0xD8,0x30,0x3F,0xCF,0xE0,0x27,0xFD,0xFD,0x00,0xC1,0x78,0xBF,0xD8,0x30,0x30,0x58,0x2F,0xE6,0x6D,0x05,0xFE,0xFF,0x7C,0x86,0x1F,0xF0,0x37,0xDF,0xEF,0xC6,0x6D,0xFC,0xFE,0x03,0x6F,0x86,0x1F,0xF0,0x37,0x9F,0xEC,0x06,0x6D,0xFC,0x06,0x03,0x63,0x86,0x18,0x30,0x31,0xD8,0x27,0xE6,0x6D,0x05,0xFC,0x7E,0x61,0x86,0x18,0x30};
const uint8_t IMPS[11] PROGMEM = { 0x22, 0x1C, 0x36, 0x14, 0x0E, 0x1E, 0x16, 0x12, 0x33, 0x14, 0x1E };       // 7 rows, then 2 for each step
const uint8_t GEAR[12] PROGMEM = { 0x04, 0x14, 0x05, 0x15, 0x06, 0x76, 0x86, 0x85, 0x94, 0xA3, 0xB2, 0xC1 };  // his shield and sword: x + 1, y
const uint8_t SKULL[11] PROGMEM = { 14, 31, 31, 21, 27, 14, 0, 0, 0, 10, 14 };      // the tall-domed one; the last 2 rows are the jaw
const uint8_t ARCH[60] PROGMEM = { 0, 0, 240, 0, 15, 176, 0, 63, 176, 0, 127, 176, 1, 239, 176, 3, 255, 240, 7, 247, 0, 15, 252, 0, 13, 240, 5, 30, 96, 7, 63, 192, 8, 63, 128, 9, 127, 0, 10, 79, 0, 11, 122, 0, 11, 126, 0, 12, 252, 0, 12, 252, 0, 12, 252, 0, 12, 132, 0, 12 };       // the round part, left half: 20 pixels of stones, then how wide half the opening is
const uint8_t FONT[56] PROGMEM = { 30, 17, 17, 17, 17, 17, 30, 31, 16, 16, 30, 16, 16, 31, 15, 16, 16, 14, 1, 1, 30, 15, 16, 16, 16, 16, 16, 15, 17, 25, 25, 21, 19, 19, 17, 31, 4, 4, 4, 4, 4, 4, 4, 4, 14, 4, 4, 4, 3, 30, 17, 17, 30, 16, 16, 16 };       // D E S C N T t P
const uint8_t WORD[10] PROGMEM = { 0, 1, 2, 3, 1, 4, 5, 2, 6, 7 };

const uint8_t SPIN[256] PROGMEM = { 115, 82, 93, 112, 135, 160, 185, 210, 236, 6, 32, 59, 85, 112, 138, 165, 195, 153, 144, 152, 167, 186, 207, 230, 253, 22, 46, 72, 97, 123, 148, 174, 236, 204, 191, 191, 200, 215, 232, 252, 17, 40, 63, 87, 111, 135, 160, 186, 14, 245, 232, 229, 234, 245, 3, 20, 39, 59, 81, 103, 126, 150, 174, 198, 44, 24, 12, 8, 11, 19, 31, 45, 62, 81, 101, 122, 143, 166, 189, 212, 73, 57, 46, 42, 43, 49, 59, 71, 86, 103, 122, 141, 162, 183, 205, 228, 102, 88, 78, 74, 74, 79, 87, 98, 111, 127, 144, 162, 181, 202, 223, 244, 130, 117, 109, 105, 105, 109, 115, 125, 137, 151, 167, 184, 202, 221, 241, 6, 158, 147, 139, 135, 135, 138, 144, 152, 163, 176, 190, 206, 223, 242, 5, 24, 185, 175, 169, 165, 164, 167, 172, 180, 189, 201, 215, 229, 245, 7, 25, 44, 213, 204, 198, 194, 194, 196, 200, 207, 216, 227, 239, 253, 12, 29, 46, 64, 240, 232, 226, 223, 222, 224, 228, 234, 243, 253, 8, 21, 35, 51, 67, 85, 11, 4, 255, 252, 251, 252, 0, 6, 13, 23, 33, 46, 59, 74, 90, 106, 39, 32, 27, 24, 23, 25, 28, 33, 40, 49, 59, 70, 83, 97, 112, 128, 66, 59, 55, 52, 51, 53, 56, 60, 67, 75, 85, 96, 108, 121, 135, 150, 93, 87, 82, 80, 79, 80, 83, 88, 94, 101, 110, 121, 132, 145, 159, 173 };       // the swirl: a quarter of it, 3 arms
#define bt last                                                  // the strip's first row (view()'s 'last' isn't in use yet: no byte of memory to spare)
__attribute__((noinline)) void box(int8_t x, uint8_t y, int8_t w, uint8_t h, uint8_t on)      // cut off at the left edge and at the strip's; nothing here reaches the right one
{
  if (x < 0) { w += x; x = 0; }
  for (; h; h--, y++)
  {
    const uint8_t q = y - bt; if (q > 5) continue;
    uint8_t *p = buf + (uint8_t)(q * 15 + ((uint8_t)x >> 3)), m = bitOf[~x & 7]; for (int8_t i = w; i > 0; i--) { if (on) *p |= m; else *p &= ~m; m >>= 1; if (!m) { m = 128; p++; } }
  }
}
__attribute__((noinline)) void sprite(const uint8_t *q, int8_t x, uint8_t foot, uint8_t step, uint8_t s)        // the imp or the skull; s: 16 = one pixel for each of his
{
  const uint8_t w = (s + 15) >> 4;
  for (uint8_t on = 0; on < 2; on++)                             // first a black edge around him, then him
    for (uint8_t n = 0; n < 9 * 8 + 12; n++)
    {
      int8_t i = n & 7; uint8_t j = n >> 3;
      if (n >= 72) { if (s != 32) break; const uint8_t g = pgm_read_byte(&GEAR[n - 72]); i = (g >> 4) - 1; j = g & 15; }
      else if (!(pgm_read_byte(q + (step && j > 6 ? j + 2 : j)) >> i & 1)) continue;
      const uint8_t Y = foot - (((9 - j) * s + 8) >> 4); if ((uint8_t)(Y + 5 - bt) > 12) continue;
      const int8_t X = x + (((i - 3) * s + 8) >> 4);
      if (on) box(X, Y, w, w, 1); else { box(X - 2, Y - 1, w + 4, w + 2, 0); box(X - 1, Y - 2, w + 2, w + 4, 0); }
    }
}
void scene(uint8_t t)                                            // one strip, 30 pictures a second
{
  const uint8_t clock = t * 13;
  for (uint8_t y = bt; y < bt + 6; y++)
  {
    const uint8_t q = y - (t < 12 ? t * 2 - 20 : 4);             // the logo
    if (q < 6) for (uint8_t i = 0; i < 12; i++) { const uint8_t b = pgm_read_byte(&RAZ[q * 12 + i]); uint8_t *p = buf + (y - bt) * 15 + 1 + i; p[0] |= b >> 4; p[1] |= b << 4; }
    if (y == 91) for (uint8_t x = 0; x < 120; x += 8) if (x < 38 || x > 80) box(x, y, 6, 1, 1);      // the floor
    if (y < 52 || y > 91) continue;
    uint8_t a = 0xFC, b = 0, c = 13;                             // the arch: its straight sides ...
    if (y < 72) { const uint8_t *q = ARCH + (y - 52) * 3; a = pgm_read_byte(q); b = pgm_read_byte(q + 1); c = pgm_read_byte(q + 2); } else if ((y - 72) % 7 == 6) a = 0x84;
    uint32_t bits = (uint32_t)a << 24 | (uint32_t)b << 16 | (uint16_t)c << 8; c &= 15;
    const uint8_t low = y >= 75; uint8_t v = low ? y - 75 : 74 - y; if (v > 15) v = 15;
    uint8_t *l = buf + (y - bt) * 15 + 5, *r = l + 4, ml = 128, mr = 1; const uint8_t *P = SPIN + v * 16 + 20, *Q = SPIN + 20 * 16 + v;
    for (uint8_t k = 20; k; k--, bits <<= 1)                     // from both edges to the middle
    {
      P--; Q -= 16;
      if (bits >> 31) { *l |= ml; *r |= mr; }
      if (k <= c)                                                // ... and the swirl; a quarter turn further it's a quarter of a wave on
      {
        uint8_t g = pgm_read_byte(P) - clock, h = pgm_read_byte(Q) + 64 - clock; if (!low) { const uint8_t q = g; g = h; h = q; }
        if (!(g & 128)) *r |= mr; if (h & 128) *l |= ml;
      }
      ml >>= 1; mr <<= 1; if (!ml) { ml = 128; mr = 1; l++; r--; }
    }
  }
  if (bt >= 30 && bt < 66)                                       // the skull; its eyes light up and it chatters when he's gone in
  {
    const uint8_t bite = t > 66 && t < 84 ? (t >> 1) % 3 ? 1 : 3 : 0;
    box(54, 48, 11, 8 + bite, 0); sprite(SKULL, 61, 59, 0, 48);
    for (uint8_t i = 0; i < 5; i++) for (uint8_t j = 0; j < 2; j++) if (pgm_read_byte(&SKULL[9 + j]) >> i & 1) box(52 + i * 3, 50 + j * 2 + bite, 3, 2, 1);
    if (t > 60) { box(56, 42, 1, 1, 1); box(62, 42, 1, 1, 1); }
  }
  if (bt >= 60 && t >= 8 && t < 78)
  {
    const uint8_t n = t - 52, step = t >> 2 & 1;
    sprite(IMPS, t < 52 ? (int16_t)((t - 8) * 7) / 4 - 17 : 60, t < 52 ? 91 : 91 - (n >> 1), step, t < 52 ? 32 : 32 - (n * 13 >> 4));
  }
  if (bt < 30) for (uint8_t i = 0; i < 10; i++)                  // the name, letter by letter
  {
    const uint8_t big = i < 7, k = t - (big ? 82 : 85) - i * 3; if (k > 127) break;
    const uint8_t x = big ? 8 + i * 12 : 53 + i * 6, y = big ? k < 3 ? 10 + k * 2 : 15 : 22, s = big + 1;
    for (uint8_t j = 0; j < 7; j++) { const uint8_t b = pgm_read_byte(&FONT[pgm_read_byte(&WORD[i]) * 7 + j]); for (uint8_t m = 0; m < 5; m++) if (b & 16 >> m) box(x + m * s, y + j * s, s, s, 1); }
  }
}
void startup()
{
  uint8_t t; while ((t = display.frames >> 1) < 179 && isHigh(MENU_PIN))
  {
    if (t < 143) for (bt = 0; bt < 96; bt += 6)
    {
      if (t > 16 && (bt < 30 ? t < 82 || t > 126 : bt < 54 && (t < 61 || t > 92))) continue;      // nothing moves there now
      scene(t); memcpy(display.screen + bt * 15, buf, 90); memset(buf, 0, 90);
    }
    else { const uint8_t n = t - 142; me.t = n * 7; tunnel(n * n >> 3); }
    pic++;
    while ((uint8_t)(display.frames >> 1) == t) TV.delay_frame(1);
  }
  while (!isHigh(MENU_PIN)) TV.delay_frame(1);                   // the press that skips it does nothing else
  PCIFR = 1 << PCIF2;                                            // and neither does a gate that came during it
}
#pragma GCC reset_options
#endif
