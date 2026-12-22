// The Arduboy object, with its own small text drawing.
//
// Arduboy2 (rather than Arduboy2Base) brings all 256 glyphs of its font and
// Print's general number formatting, and its boot logo prints the unit name
// with them. The game prints only ASCII 32-90, so it uses Arduboy2Base and
// these few calls instead, with the same glyphs (font.h): the same
// print / setCursor / setTextSize names, drawn the same way (a 6x8 cell, the
// background cleared, scaled by the text size).
#pragma once
#include <Arduboy2.h>

class RustBoy : public Arduboy2Base {
 public:
  void setCursor(int16_t x, int16_t y) { tx = x; ty = y; }
  void setTextSize(uint8_t s) { ts = s; }
  void print(char c);
  void print(const __FlashStringHelper* s);
  void printAt(int16_t x, int16_t y, const __FlashStringHelper* s);
  void print(uint16_t n);
  void print(uint8_t n) { print((uint16_t)n); }
  void print(int n) { print((uint16_t)n); }
 private:
  int16_t tx, ty;
  uint8_t ts = 1;
};

extern RustBoy arduboy;

// The n-th string of a flash table of strings that each end in a 0.
const __FlashStringHelper* nthText(const char* p, uint8_t n);
