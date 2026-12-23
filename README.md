# Dust 'n Rust
A wasteland combat racer for the Arduboy.

![A race: a fuel drum hits, a box gives one back, and it takes the lead](docs/img/play.gif)

Kart-style racing seen from behind your rig, over a ground that turns with
you. It is a roguelike: a run is a chain of races on circuits generated from a
seed, and it ends when you come last or your rig is wrecked.

- Drift through the bends and let go for a boost.
- Seven weapons from item boxes, from harpoons to dust storms.
- A garage between races: mend the hull, or build up speed, handling and
  weapons with 18 perks to choose from.
- A duel with a warlord every 4th race.
- Every circuit comes from a seed you can share, and a run can be put down and
  picked up later.

Made for the original (non-FX) Arduboy. It needs only the Arduboy2 library.
**Version 1.0.**

## Playtest results
Bots play thousands of seeded runs through the real game code. The
[playtest dashboard](docs/playtest/README.md) has the numbers and charts: how
far each bot gets, places race by race, what each garage build and perk is
worth, and weapon hit rates. The average bot reaches race 5.3 on average,
the expert 22.2.

![Share of runs still going at each race, per bot](docs/playtest/runs_by_race.png)

## Controls
| Button | In a race |
|---|---|
| Left, right | Steer. The rig accelerates by itself |
| Down | Brake |
| A | Hold in a bend to drift: steer into the bend to turn harder, against it to run straight. The LED flashes blue once it has earned a boost; let go to fire it |
| B (tap) | Use the item you hold |
| B with Down | Drop it behind you, or fire a harpoon backwards |
| B (title, garage) | What each weapon does |
| B (hold) | Pause and see the circuit. Press A as well to quit to the title; the run is kept |

![The title, the start, a rival alongside, a drift, the pause map, the result](docs/img/race.png)

Sand halves your speed. Lost in it? The arrows at the top point back to
the road. Come 3rd or better in 3 laps to go on to the garage and the next race,
where the rivals are a little faster. Wreck every rival and you win on the spot.

## Weapons
![The weapon list, a harpoon ready, a hound's hit, a drum in flight, driving over spikes, plating](docs/img/weapons.png)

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
When you pick up an item, a line under it says what it does. The same line
names the weapon when you are hit or hit a rival.

The bar at the top left is your hull: 10 points to start with, against 6 for a
rival (more as the run goes on).

`!` marks beside your rig and a pip mean a shot is coming from behind.

## The garage
![The garage, a perk to pick, a warlord at the start, the duel, a warlord beaten, a run to go on with](docs/img/run.png)

Damage stays with you from race to race. After each one you are paid in scrap:
10, 8 or 6 by place, 5 for each rig you wreck, and 1 for a box you drive
through with your hands full. Spend it on:

- **Hull:** 1 scrap mends 2 points.
- **Three trees** of 9 levels, each a little dearer than the last. At levels 2,
  5 and 8 you pick one of two perks for good.

| Tree | Each level | Level 2 | Level 5 | Level 8 |
|---|---|---|---|---|
| Engine | Top speed, pick-up | Hot start: boost at the flag, or Slipstream: faster behind a rig | Long burn: boosts last longer, or Ram: boosted rams hurt | Redline: faster on half a hull, or Spike trail: boosts drop spikes |
| Chassis | Turning; hull every 2nd level | Dune tyres: less slow in sand, or Quick sparks: drifts charge sooner | Roll cage: shorter spin-outs, or Spiked rims: sideswipes hurt | Double drift: a long drift gives a big boost, or Skid plate: spikes can't hurt you |
| Arsenal | Damage, and hits spin rivals for longer | Hunter: more harpoons and hounds, or Trapper: more spikes and drums | Twin: those fire twice, or Heavy: they hit harder | Hoarder: hold two items, or Scavenger: scrap for every hit |

The bottom line in the garage takes turns showing the perks you hold.

## Warlords
Every 4th race is a duel with one of four warlords: Grind (spikes and drums),
Kennel (hounds), Bulwark (plating) and Sirocco (dust storms). Beat them over
the line or wreck them; second place ends the run. Winning pays 12 extra.

## Tips
- Mend the hull before a duel. A warlord carries more hull than you do.
- Drift only as long as the bend lasts. Sand wipes out the boost you have
  charged.
- In front, keep spikes for whoever is behind you. At the back, save nitro for
  a straight.
- Plating is worth holding until you hear a shot coming.

## Seeds and saving
On the title, up and down choose a row. On SEED, left and right change it by
one, A picks a new one and B brings back the last one played. The same seed
always gives the same circuits.

The run is saved in the garage and at every start. Quit or switch off, and
CONTINUE on the title takes you back to the garage. A lost run is gone.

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
- Quitting or switching off in the middle of a race goes back to the garage
  before it, so a race that goes badly can be tried again.
- The four warlords share one sprite, and differ in name and weapons.
- Your own weapons fired backwards are not seen, as nothing behind you is.
- With 8 shots and drops on the track, a new one replaces the oldest drop.
- The bots in the Monte Carlo steer worse than people do. Use them to
  compare rules, not to predict how far you will get.

## Building and testing
- `tools/build_hex.sh` builds `build/DustNRust/DustNRust.hex` and prints its
  size (needs `gcc-avr avr-libc binutils-avr`).
- `make -C test`: unit tests. `make -C test sim`: the whole sketch on a mock
  Arduboy, with screenshots in `test/shots/`.
- `make -C test mc && test/mc --bot average --perks`: Monte Carlo bots, who shop
  in the garage (`--build engine` and so on). `python3 tools/playtest_report.py`
  runs them all and rewrites the dashboard in `docs/playtest/` (needs matplotlib).
- `make -C emulator test`: the real .hex in the Ardens emulator, and a build
  with a bot driving and fighting, to measure the frame rate.
- `make -C emulator web-test`: a one-file browser player in `build/web/`.
- `tools/gen_images.py` makes the pictures on this page (needs Pillow).

The tooling comes from ZabArduMaze and Emberdeep. The emulator is
[Ardens](https://github.com/tiberiusbrown/Ardens) by Peter Brown (MIT).
