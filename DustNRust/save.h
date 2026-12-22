// EEPROM save: furthest race, runs, last seed.
#pragma once
#include <stdint.h>

// ZabArduMaze uses 0x1B0-0x1D2 and Emberdeep 0x1E0-0x23F, so all three
// games keep their saves on one Arduboy.
#define SAVE_ADDR 0x250

struct SaveData {
  uint8_t magic[2];     // 'D', 'R'
  uint8_t best;         // furthest race reached
  uint16_t runs;
  uint16_t lastSeed;
};
extern SaveData save;
void saveLoad();
void saveWrite();       // only writes the bytes that changed
