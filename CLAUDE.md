# Dust 'n Rust: notes for Claude

Arduboy (ATmega32u4, non-FX) wasteland combat racer: kart-style, seen from
behind over a rotating ground, as a seeded roguelike run with upgrade trees.
The sketch is in `DustNRust/` and needs only the Arduboy2 library. Player docs:
`README.md`. Design, the user's decisions, the trees and the phases:
`docs/DESIGN.md`. Phases 1 to 3 are done; phase 4 (scrap, garage,
trees, suspend save) is next.
All names, art and sound are original: nothing from any film or game.

Tooling was copied (not shared) from ZabArduMaze and ZabArduDungeonCrawler
(Emberdeep). Don't change those repositories.

## Hard limits (check after every game change)
- Flash 28 672 B usable. Now 20 620 B.
- RAM 2 560 B. Data + bss 2 149 B (screen 1 024, circuit bitmap 512,
  waypoints 128); 307 B of stack free at the lowest (keep 200). **RAM is the tight
  budget.** No heap, no recursion, all memory static.
- 30 fps. CPU load in a race: 80% at the highest, 65% on average
  (`expect-load` in the emulator scripts; making a circuit between races shows
  100%, which is fine). Keep the highest under 97%.
- No floats, no Arduino `random()`: `fxRand()` for effects, `rngNext()` for
  circuits and item rolls only, so seeded runs replay. Constant tables: mark them `ROM` and
  read them with `romU8`/`romS8`.
- Speeds stay at or under `SPEED_CAP` (a frame's step is 8 bits).
- EEPROM: 7 bytes from 0x250. ZabArduMaze uses 0x1B0-0x1D2 and Emberdeep
  0x1E0-0x23F; don't overlap them.

## Tests (run them all before committing a game change)
- `make -C test`: circuits over 3 000 seeds, driving, 400 races, replay,
  every weapon, the item odds.
- `make -C test sim`: the whole sketch on `test/mock/`, shots in
  `test/shots/`.
- `make -C emulator test`: the .hex in Ardens; shots in `build/shots/`. The
  script pokes seed BEEF into the save, so it always gets the same circuit.
  `autoplay.txt` runs a copy built with AUTOPLAY (a bot drives and fights).
- `make -C test mc`, then `test/mc --bot novice|average|expert`: places by
  race. Tuning knobs in `config.h` can be set with -D. Now: the novice
  bot reaches race 2.8, the average 5.5 and the expert 11.6. The user found
  race 1 about right, so keep the average near 5.5.
- `make -C emulator web-test`: the browser player in headless Chromium.
- They are independent: run them side by side.

## Code map
- `config.h`: world units (1 024 a cell, 64x64 cells, wraps), tuning.
- `track.*`: map PRNG, `sin8`, `trackGenerate` (16 points on a ring,
  Catmull-Rom to 64 waypoints, rejected if it leaves the map, nears itself or
  has a needle; each retry is tamer), `roadMap`, `way[]`.
- `race.*`: `Kart`, `drive()` (heading `ang` against motion `mov` makes the
  slide), drift boost, bumps, `progress()` (only a few waypoints ahead count,
  so there are no shortcuts across the middle), places, `driveBot()` (returns
  buttons; rivals, the lost-in-the-sand arrows and the test bots use it).
- `weapons.*`: item boxes (12, placed from the waypoints; only their timers
  are stored), `shot[8]` for everything flying or lying about, odds and
  damage tables, `hitKart()` (spin, then `SPIN_GRACE` frames of safety),
  `botFire()`. Items roll on the map PRNG, so replays hold. `racing(k)` is
  false for wrecks and finished rigs. B fires when let go (`race.bHeld`).
- `render.*`: `groundRow()` is hand-written assembly with a C++ twin; build
  with -DGROUND_C and compare screen hashes after changing either.
  `addThing()` projects anything standing on the map; `blit()` draws a sprite
  over its own black backing.
- `feedback.*`: LED, two-pin effects, jingles (Emberdeep's player, note
  lengths for 30 fps). `text.*`, `font.h`: small text on Arduboy2Base.
- `sprites.h` and `logo.h` are generated: edit `tools/gen_sprites.py` and
  `tools/gen_logo.py`, then run them.

## Working conventions
- Branch `claude/dazzling-cerf-26yb6a`, draft PR Zabin/ZabArduRace#1. Keep
  its description up to date (`gh api -X PATCH`).
- Prefer cutting corners over gold-plating, but it must run on a real
  Arduboy, and every cut corner goes in the README's "Known shortcuts".
- Check visual changes in screenshots.
- Ask the user before publishing anything new outside the repository.
  Approved and private to the user: the browser player, artifact "Dust 'n
  Rust Emulator" (slug 221026de-8600-40f8-861b-0d7105086be3). Republish
  `build/web/dustnrust-emulator.html` there after a phase. The user plays it
  on a phone.
- The user builds in the Arduino IDE on Windows and plays on an original
  Arduboy.
