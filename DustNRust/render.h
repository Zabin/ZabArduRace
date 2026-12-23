// Drawing: the rotating ground, rigs and roadside, HUD, map, logo.
#pragma once
#include <stdint.h>
class __FlashStringHelper;

void drawRace();
void drawMap();        // the circuit and the rigs, 64x64 at the left
void drawLogo();
void drawGuide();       // every weapon's icon and what it does
void printHex4(uint16_t v);
void printTime(uint16_t frames);   // seconds and tenths
const __FlashStringHelper* warName(uint8_t number);
void printPlace(uint8_t p);        // 1ST, 2ND, ...
