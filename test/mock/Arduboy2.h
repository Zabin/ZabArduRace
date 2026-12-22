// Desktop stand-in for the parts of Arduboy2 the game uses. Drawing goes to
// a real 128x64 buffer so the sim can save screenshots. Text is drawn with a
// tiny built-in 3x5 font, so it is readable but not the real Arduboy font.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "avr/pgmspace.h"

class __FlashStringHelper;   // as in Arduino: F() strings have their own type
#define F(s) (reinterpret_cast<const __FlashStringHelper*>(s))
#define WHITE 1
#define BLACK 0
#define WIDTH 128
#define HEIGHT 64
#define LEFT_BUTTON  0x20
#define RIGHT_BUTTON 0x40
#define UP_BUTTON    0x80
#define DOWN_BUTTON  0x10
#define A_BUTTON     0x08
#define B_BUTTON     0x04
#define EEPROM_STORAGE_SPACE_START 16

long random(long lo, long hi);
long random(long hi);

extern uint8_t mockButtons;     // set by the sim each frame
extern uint8_t mockLed[3];
extern bool mockInverted;
extern int mockTones;

class Arduboy2Audio {
 public:
  bool en = true;
  bool enabled() { return en; }
  void on() { en = true; }
  void off() { en = false; }
  void saveOnOff() {}
};

class BeepPin1 {
 public:
  void begin() {}
  void tone(uint16_t, uint8_t) { mockTones++; }
  void timer() {}
  void noTone() {}
  static uint16_t freq(float hz) { return hz > 0 ? (uint16_t)(1000000.0f / hz) : 0; }
};

class BeepPin2 {
 public:
  void begin() {}
  void tone(uint16_t, uint8_t) { mockTones++; }
  void timer() {}
  void noTone() {}
};

class Arduboy2 {
 public:
  static uint8_t sBuffer[1024];
  static uint8_t* getBuffer() { return sBuffer; }
  static bool lit(int x, int y) { return sBuffer[(y >> 3) * 128 + x] >> (y & 7) & 1; }
  uint16_t frameCount = 0;
  Arduboy2Audio audio;
  uint8_t cur = 0, prev = 0;
  int16_t cx = 0, cy = 0;
  uint8_t textSize = 1;

  void begin() { clear(); }
  void beginDoFirst() { clear(); }
  void waitNoButtons() {}
  void setFrameRate(uint8_t) {}
  void initRandomSeed() {}
  static unsigned long generateRandomSeed() { return 0xD4C3; }
  bool nextFrame() { frameCount++; return true; }
  void pollButtons() { prev = cur; cur = mockButtons; }
  bool pressed(uint8_t b) { return (cur & b) == b; }
  uint8_t buttonsState() { return mockButtons; }
  bool justPressed(uint8_t b) { return (cur & b) && !(prev & b); }
  bool justReleased(uint8_t b) { return !(cur & b) && (prev & b); }
  void clear() { memset(sBuffer, 0, sizeof(sBuffer)); }
  void display() {}
  void setRGBled(uint8_t r, uint8_t g, uint8_t b) { mockLed[0] = r; mockLed[1] = g; mockLed[2] = b; }
  void invert(bool i) { mockInverted = i; }

  void drawPixel(int16_t x, int16_t y, uint8_t c) {
    if (x < 0 || y < 0 || x > 127 || y > 63) return;
    uint8_t& b = sBuffer[(y >> 3) * 128 + x], m = 1 << (y & 7);
    if (c) b |= m; else b &= ~m;
  }
  void fillRect(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t c) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) drawPixel(x + i, y + j, c);
  }
  void drawFastHLine(int16_t x, int16_t y, uint8_t w, uint8_t c) { for (int i = 0; i < w; i++) drawPixel(x + i, y, c); }
  void drawFastVLine(int16_t x, int16_t y, uint8_t h, uint8_t c) { for (int j = 0; j < h; j++) drawPixel(x, y + j, c); }
  // Midpoint circle, like Arduboy2's.
  void drawCircle(int16_t x0, int16_t y0, uint8_t r, uint8_t c) {
    int16_t f = 1 - r, ddx = 1, ddy = -2 * r, x = 0, y = r;
    drawPixel(x0, y0 + r, c); drawPixel(x0, y0 - r, c); drawPixel(x0 + r, y0, c); drawPixel(x0 - r, y0, c);
    while (x < y) {
      if (f >= 0) { y--; ddy += 2; f += ddy; }
      x++; ddx += 2; f += ddx;
      drawPixel(x0 + x, y0 + y, c); drawPixel(x0 - x, y0 + y, c); drawPixel(x0 + x, y0 - y, c); drawPixel(x0 - x, y0 - y, c);
      drawPixel(x0 + y, y0 + x, c); drawPixel(x0 - y, y0 + x, c); drawPixel(x0 + y, y0 - x, c); drawPixel(x0 - y, y0 - x, c);
    }
  }
  void drawRect(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t c) {
    for (int i = 0; i < w; i++) { drawPixel(x + i, y, c); drawPixel(x + i, y + h - 1, c); }
    for (int j = 0; j < h; j++) { drawPixel(x, y + j, c); drawPixel(x + w - 1, y + j, c); }
  }
  static Arduboy2* self;
  static void drawBitmap(int16_t x, int16_t y, const uint8_t* bmp, uint8_t w, uint8_t h, uint8_t c) {
    for (int i = 0; i < w; i++)
      for (int j = 0; j < h; j++)
        if (bmp[i + (j / 8) * w] & (1 << (j & 7))) self->drawPixel(x + i, y + j, c);
  }

  void setCursor(int16_t x, int16_t y) { cx = x; cy = y; }
  void setTextSize(uint8_t s) { textSize = s; }
  void print(char ch);
  void print(const char* s) { while (*s) print(*s++); }
  void print(const __FlashStringHelper* s) { print(reinterpret_cast<const char*>(s)); }
  void printAt(int16_t x, int16_t y, const __FlashStringHelper* s) { setCursor(x, y); print(s); }
  void print(long v) {
    char buf[12];
    snprintfNum(buf, v);
    print((const char*)buf);
  }
  void print(int v) { print((long)v); }
  void print(unsigned int v) { print((long)v); }
  void print(unsigned char v) { print((long)v); }
  void print(unsigned long v) { print((long)v); }
 private:
  static void snprintfNum(char* buf, long v);
};

// The game uses Arduboy2Base and draws its own text (text.cpp).
typedef Arduboy2 Arduboy2Base;
