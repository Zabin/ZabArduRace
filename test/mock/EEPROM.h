// Desktop stand-in for the Arduino EEPROM library.
#pragma once
#include <string.h>
#include <stdint.h>
struct MockEEPROM {
  uint8_t data[1024];
  MockEEPROM() { memset(data, 0xFF, sizeof(data)); }
  template <typename T> T& get(int addr, T& t) { memcpy(&t, data + addr, sizeof(T)); return t; }
  template <typename T> const T& put(int addr, const T& t) { memcpy(data + addr, &t, sizeof(T)); return t; }
  uint8_t read(int addr) { return data[addr]; }
  void update(int addr, uint8_t v) { data[addr] = v; }
};
extern MockEEPROM EEPROM;
// avr-libc's block routines (avr/eeprom.h), which the save code uses.
inline void eeprom_read_block(void* dst, const void* src, size_t n) {
  memcpy(dst, EEPROM.data + (uintptr_t)src, n); }
inline void eeprom_update_block(const void* src, void* dst, size_t n) {
  memcpy(EEPROM.data + (uintptr_t)dst, src, n); }
inline uint8_t eeprom_read_byte(const uint8_t* a) { return EEPROM.data[(uintptr_t)a]; }
inline void eeprom_update_byte(uint8_t* a, uint8_t v) { EEPROM.data[(uintptr_t)a] = v; }
