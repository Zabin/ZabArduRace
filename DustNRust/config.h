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
// A drift's turn a frame, of 65536 a circle: DRIFT_TURN by itself, plus or
// minus 16 x DRIFT_STEER for steering with or against it. It eases in over
// DRIFT_EASE frames. The motion closes DRIFT_GRIP 16ths of the gap to the
// nose a frame, so more grip is less slide. (Plain steering turns 448.)
#ifndef DRIFT_TURN
#define DRIFT_TURN 320
#endif
#ifndef DRIFT_STEER
#define DRIFT_STEER 20
#endif
#ifndef DRIFT_EASE
#define DRIFT_EASE 5
#endif
#ifndef DRIFT_GRIP
#define DRIFT_GRIP 4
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
#ifndef HARD_RACE
#define HARD_RACE 10          // from here on they gain 2 a race
#endif
#define SPEED_CAP 4000        // so a frame's step fits 8 bits (speed / 16 <= 255)
#ifndef PLAYER_HULL
#define PLAYER_HULL 10
#endif
#ifndef RIVAL_HULL
#define RIVAL_HULL 6
#endif
// The garage: scrap for places, wrecks and trees.
#ifndef PAY_1ST
#define PAY_1ST 10
#define PAY_2ND 8
#define PAY_3RD 6
#endif
#ifndef PAY_WRECK
#define PAY_WRECK 5
#endif
#ifndef COST_BASE
#define COST_BASE 5           // a tree's first level; one more for each after it
#endif
#ifndef REPAIR_POINTS
#define REPAIR_POINTS 2       // points of hull mended for 1 scrap
#endif
#ifndef SLIP_SPEED
#define SLIP_SPEED 12         // percent, close behind a rig
#endif
#ifndef ENGINE_SPEED
#define ENGINE_SPEED 4        // quarters of a percent of top speed a level
#endif
#ifndef ARSENAL_SPIN
#define ARSENAL_SPIN 7        // frames longer a level that the player's hits spin a rig
#endif
#ifndef ARSENAL_ODDS
#define ARSENAL_ODDS 7        // 16ths of a point of damage a level adds to a hit
#endif
#ifndef RIVAL_HULL_EVERY
#define RIVAL_HULL_EVERY 4    // races for each extra point of rivals' hull
#endif
// Every 4th race is a duel with a warlord: rig 1, alone.
#define DUEL_EVERY 4
#ifndef WAR_HULL
#define WAR_HULL 10           // plus 1 for each race into the run
#endif
#ifndef WAR_REARM
#define WAR_REARM 250         // frames between the items a warlord gets by itself
#endif
#ifndef WAR_SPEED
#define WAR_SPEED (-2)        // percent, against the other rivals
#endif
#ifndef PAY_WARLORD
#define PAY_WARLORD 12        // on top of the pay for coming first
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
