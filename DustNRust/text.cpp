#include "text.h"
#include "font.h"

// Eight rows of one column, lit and dark, straight into the screen buffer:
// pixel by pixel, a line of text in a race cost a fifth of a frame.
static void put(int16_t x, uint8_t y, uint8_t bits) {
  uint8_t page = y >> 3, m = 1 << (y & 7);
  if (x < 0 || x > 127 || page > 7) return;
  uint16_t lit = bits * m, keep = ~(255 * m);
  uint8_t* p = arduboy.getBuffer() + page * 128 + x;
  *p = (*p & (uint8_t)keep) | (uint8_t)lit;
  if (page < 7) p[128] = (p[128] & (keep >> 8)) | (lit >> 8);
}

// One character in a 6x8 cell (the 6th column and anything outside the
// glyph cleared, as Arduboy2 does), each pixel ts x ts; ts is 1 or 2.
void RustBoy::print(char c) {
  uint8_t i = (uint8_t)c - FONT_FIRST;
  if (i > FONT_LAST - FONT_FIRST) i = 0;   // anything else prints as a space
  const uint8_t* g = FONT + i * 5;
  for (uint8_t col = 0; col < 6; col++) {
    uint8_t bits = col < 5 ? pgm_read_byte(g + col) : 0;
    if (ts == 1) { put(tx++, ty, bits); continue; }
    uint8_t top = 0, low = 0;
    for (uint8_t k = 0; k < 4; k++) {
      if (bits >> k & 1) top |= 3 << (k * 2);
      if (bits >> (k + 4) & 1) low |= 3 << (k * 2);
    }
    for (uint8_t k = 0; k < 2; k++) { put(tx, ty, top); put(tx++, ty + 8, low); }
  }
}

void RustBoy::print(const __FlashStringHelper* s) {
  const char* p = (const char*)s;
  while (char c = pgm_read_byte(p++)) print(c);
}

void RustBoy::printAt(int16_t x, int16_t y, const __FlashStringHelper* s) {
  setCursor(x, y);
  print(s);
}

// Unsigned decimal, without Print's 32-bit division.
void RustBoy::print(uint16_t n) {
  char buf[5];
  uint8_t k = 0;
  do { buf[k++] = '0' + n % 10; n /= 10; } while (n);
  while (k) print(buf[--k]);
}

const __FlashStringHelper* nthText(const char* p, uint8_t n) {
  while (n) if (!pgm_read_byte(p++)) n--;
  return (const __FlashStringHelper*)p;
}
