// Drawing: the rotating ground, rigs and roadside, HUD, map, logo.
#pragma once
#include <stdint.h>

void drawRace();
void drawMap();        // the circuit and the rigs, 64x64 at the left
void drawLogo();
void printHex4(uint16_t v);
void printTime(uint16_t frames);   // seconds and tenths
void printPlace(uint8_t p);        // 1ST, 2ND, ...
