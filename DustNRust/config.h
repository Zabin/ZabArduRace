// Shared constants. Pure C++ (no Arduboy headers) so the game logic can also
// be compiled and tested on a desktop machine.
#pragma once
#include <stdint.h>

#define FPS 30

// The world is 64x64 cells and wraps. Positions are 16-bit: 1024 a cell.
#define CELL 1024
#define MAP_BYTES 512         // 64x64 cells, 1 bit each: road or not

#define WAYPOINTS 64          // round the circuit; a power of two
#define KARTS 4               // the player is kart 0
#define LAPS 3
#define COUNTDOWN (3 * FPS)
#define HOLD_PAUSE 12         // frames of holding B to pause

// Buttons, with Arduboy2's bit values, so the sketch passes
// arduboy.buttonsState() straight in and tests pass their own bytes.
#define BTN_UP    0x80
#define BTN_RIGHT 0x40
#define BTN_LEFT  0x20
#define BTN_DOWN  0x10
#define BTN_A     0x08
#define BTN_B     0x04

// Tuning. Speeds are 1/16 of a position unit a frame. #ifndef so the Monte
// Carlo can build variants with -D.
#ifndef TOP_SPEED
#define TOP_SPEED 3000        // about 5.5 cells a second
#endif
#ifndef BOOST_SPEED
#define BOOST_SPEED 900       // added to the top speed while boosting
#endif
#ifndef DRIFT_CHARGE
#define DRIFT_CHARGE 22       // frames of drift that earn a boost
#endif
#ifndef DRIFT_BOOST
#define DRIFT_BOOST 26        // frames of boost for it
#endif
#ifndef RIVAL_SPEED
#define RIVAL_SPEED 82        // rivals' top speed, percent of TOP_SPEED; +1 a race
#endif
#define SPEED_CAP 4000        // so a frame's step fits 8 bits (speed / 16 <= 255)
#ifndef PLAYER_HULL
#define PLAYER_HULL 10
#endif
#ifndef RIVAL_HULL
#define RIVAL_HULL 6
#endif
#define SPIN_GRACE 30         // frames after a spin-out when nothing can hit
#define SPIN_TIME (SPIN_GRACE + 24)
#ifndef HARPOON_BEND
#define HARPOON_BEND 2         // how far a harpoon turns a frame, 256 a circle
#endif
#define NITRO_TIME 50
#define PLATE_TIME 180
#define STORM_TIME 90
#ifndef CATCHUP
#define CATCHUP 1             // 0 turns the rivals' catch-up off
#endif

// Constant tables live in flash (PROGMEM) on the Arduboy: a plain const
// array is copied into RAM at start-up. ROM marks one, romS8/romU8 read it.
#ifdef __AVR__
#include <avr/pgmspace.h>
#define ROM PROGMEM
#define romU8(a) ((uint8_t)pgm_read_byte(&(a)))
#else
#define ROM
#define romU8(a) ((uint8_t)(a))
#endif
#define romS8(a) ((int8_t)romU8(a))
