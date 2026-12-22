#include "text.h"
#include "font.h"

// One character in a 6x8 cell (the 6th column and anything outside the
// glyph cleared, as Arduboy2 does), each pixel ts x ts.
void RustBoy::print(char c) {
  uint8_t i = (uint8_t)c - FONT_FIRST;
  if (i > FONT_LAST - FONT_FIRST) i = 0;   // anything else prints as a space
  const uint8_t* g = FONT + i * 5;
  for (uint8_t col = 0; col < 6; col++) {
    uint8_t bits = col < 5 ? pgm_read_byte(g + col) : 0;
    for (uint8_t row = 0; row < 8; row++, bits >>= 1)
      fillRect(tx + col * ts, ty + row * ts, ts, ts, bits & 1);
  }
  tx += 6 * ts;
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
