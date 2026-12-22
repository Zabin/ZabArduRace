# Dust 'n Rust
A wasteland combat racer for the Arduboy.

Kart-style racing seen from behind your rig, over a ground that turns with
you. It is a roguelike: a run is a chain of races on seeded, generated
circuits, and it ends when you come last. It runs on an original (non-FX)
Arduboy and needs only the Arduboy2 library.

![Title, start, racing, a drift, the pause map](docs/img/slice.png)

**Status: phase 2 of 6, the drivable slice.** Circuits, driving, drifting,
three rivals, laps, places and the chain of races work. Weapons, hull
damage, scrap, the garage with its upgrade trees, and the warlords come next:
see `docs/DESIGN.md`.

## Controls
| Button | In a race |
|---|---|
| Left, right | Steer. The rig accelerates by itself |
| Down | Brake |
| A | Hold in a bend to drift. The LED flashes blue once it has earned a boost; let go to fire it |
| B (hold) | Pause and see the circuit. Press A as well to quit the run |

Sand halves your speed. Lost in it? The arrows at the top point back to
the road. Come 3rd or better in 3 laps to go on to the next race, where the
rivals are a little faster.

On the title, up and down choose a row. On SEED, left and right change it by
one, A picks a new one and B brings back the last one played. The same seed
always gives the same circuits.

## Install on an Arduboy
1. Download the whole repository (Code, Download ZIP) and unpack it. The
   sketch needs every file in `DustNRust/`, not just the `.ino`.
2. In the Arduino IDE, install the **Arduboy2** library (Library Manager).
3. Open `DustNRust/DustNRust.ino`, choose **Arduino Leonardo** as the board,
   pick the port and press Upload.

## Known shortcuts
- No walls and no crashes into scenery: totems and gate posts are only drawn.
- Rigs behind you are not shown, except on the pause map.
- Every rival looks the same and is always drawn from behind, whichever way
  it faces.
- The run can't be suspended yet: switching off loses it.
- The bots in the Monte Carlo steer worse than people do. Use them to
  compare rules, not to predict how far you will get.

## Building and testing
- `tools/build_hex.sh` builds `build/DustNRust/DustNRust.hex` and prints its
  size (needs `gcc-avr avr-libc binutils-avr`).
- `make -C test`: unit tests. `make -C test sim`: the whole sketch on a mock
  Arduboy, with screenshots in `test/shots/`.
- `make -C test mc && test/mc --bot average`: Monte Carlo bots.
- `make -C emulator test`: the real .hex in the Ardens emulator.
- `make -C emulator web-test`: a one-file browser player in `build/web/`.

The tooling comes from ZabArduMaze and Emberdeep. The emulator is
[Ardens](https://github.com/tiberiusbrown/Ardens) by Peter Brown (MIT).
