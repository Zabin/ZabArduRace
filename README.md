# Dust 'n Rust
A wasteland combat racer for the Arduboy.

Kart-style racing seen from behind your rig, over a ground that turns with
you. It is a roguelike: a run is a chain of races on seeded, generated
circuits, and it ends when you come last or your rig is wrecked. It runs on an original (non-FX)
Arduboy and needs only the Arduboy2 library.

![Title, start, racing, a drift, the pause map](docs/img/slice.png)

![An item held, item boxes, plating, a hound and a fuel drum in flight, a rival ahead](docs/img/weapons.png)

**Status: phase 3 of 6, weapons and hull.** Circuits, drifting, three armed
rivals, seven weapons, hull damage and the chain of races work. Scrap, the
garage with its upgrade trees, and the warlords come next: see
`docs/DESIGN.md`.

## Controls
| Button | In a race |
|---|---|
| Left, right | Steer. The rig accelerates by itself |
| Down | Brake |
| A | Hold in a bend to drift. The LED flashes blue once it has earned a boost; let go to fire it |
| B (tap) | Use the item you hold |
| B with Down | Drop it behind you, or fire a harpoon backwards |
| B (hold) | Pause and see the circuit. Press A as well to quit the run |

Sand halves your speed. Lost in it? The arrows at the top point back to
the road. Come 3rd or better in 3 laps to go on to the next race, where the
rivals are a little faster.

## Weapons
Drive through a crossed box to get an item. You hold one at a time, and the
further back you are, the better the odds of a strong one.

| Item | What it does | Hull damage |
|---|---|---|
| Harpoon | A fast shot that bends a little toward its target | 2 |
| Hound | A rocket that follows the road to a rig ahead | 2 |
| Spikes | Dropped behind you | 1 |
| Fuel drum | Lobbed ahead or dropped; the blast hits everyone near, you too | 3 |
| Nitro | A long boost | |
| Plating | Stops one hit, and your rams do damage while it lasts | 1 a ram |
| Dust storm | Slows every rig ahead of you | |

A hit spins you out, and nothing can hit you again until you stop blinking.
The bar at the top left is your hull: 10 points for you, 6 for each rival.
`!` marks beside your rig and a pip mean a shot is coming from behind.

## Seeds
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
- The hull is whole again at every race until the garage exists to repair it.
- Your own weapons fired backwards are not seen, as nothing behind you is.
- With 8 shots and drops on the track, a new one replaces the oldest drop.
- The run can't be suspended yet: switching off loses it.
- The bots in the Monte Carlo steer worse than people do. Use them to
  compare rules, not to predict how far you will get.

## Building and testing
- `tools/build_hex.sh` builds `build/DustNRust/DustNRust.hex` and prints its
  size (needs `gcc-avr avr-libc binutils-avr`).
- `make -C test`: unit tests. `make -C test sim`: the whole sketch on a mock
  Arduboy, with screenshots in `test/shots/`.
- `make -C test mc && test/mc --bot average`: Monte Carlo bots.
- `make -C emulator test`: the real .hex in the Ardens emulator, and a build
  with a bot driving and fighting, to measure the frame rate.
- `make -C emulator web-test`: a one-file browser player in `build/web/`.

The tooling comes from ZabArduMaze and Emberdeep. The emulator is
[Ardens](https://github.com/tiberiusbrown/Ardens) by Peter Brown (MIT).
