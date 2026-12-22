# Dust 'n Rust: notes for Claude

Arduboy (ATmega32u4, non-FX) wasteland combat racer: kart-style, seen from
behind over a rotating ground, as a seeded roguelike run with upgrade trees.
The sketch is in `DustNRust/` and needs only the Arduboy2 library. Player docs:
`README.md`. Design, the user's decisions, the trees and the phases:
`docs/DESIGN.md`. Phases 1 and 2 are done; phase 3 (weapons, hull) is next.
All names, art and sound are original: nothing from any film or game.

Tooling was copied (not shared) from ZabArduMaze and ZabArduDungeonCrawler
(Emberdeep). Don't change those repositories.

## Hard limits (check after every game change)
- Flash 28 672 B usable. Now 16 130 B.
- RAM 2 560 B. Data + bss 2 017 B (screen 1 024, circuit bitmap 512,
  waypoints 128); 440 B of stack free at the lowest. **RAM is the tight
  budget.** No heap, no recursion, all memory static.
- 30 fps. CPU load in a race: 73% at the highest, 58% on average
  (`expect-load` in the emulator script). Keep the highest under 97%.
- No floats, no Arduino `random()`: `fxRand()` for effects, `rngNext()` for
  circuits only, so seeded runs replay. Constant tables: mark them `ROM` and
  read them with `romU8`/`romS8`.
- Speeds stay at or under `SPEED_CAP` (a frame's step is 8 bits).
- EEPROM: 7 bytes from 0x250. ZabArduMaze uses 0x1B0-0x1D2 and Emberdeep
  0x1E0-0x23F; don't overlap them.

## Tests (run them all before committing a game change)
- `make -C test`: circuits over 3 000 seeds, driving, 400 races, replay.
- `make -C test sim`: the whole sketch on `test/mock/`, shots in
  `test/shots/`.
- `make -C emulator test`: the .hex in Ardens; shots in `build/shots/`. The
  script pokes seed BEEF into the save, so it always gets the same circuit.
- `make -C test mc`, then `test/mc --bot novice|average|expert`: places by
  race. Tuning knobs in `config.h` can be set with -D. Now: the average bot
  reaches race 5.8 and the expert 21.9; the novice loses race 1 in 90 % of
  runs because it can't stay on the road, so don't tune by it.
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
- Ask the user before publishing anything outside the repository.
- The user builds in the Arduino IDE on Windows and plays on an original
  Arduboy.
