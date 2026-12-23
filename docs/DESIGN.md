# Dust 'n Rust: design

A wasteland combat racer for the original Arduboy (ATmega32u4, no FX chip):
kart-style racing with weapons, played as a roguelike run, with upgrade
trees for speed, handling and weapons. Original setting, names, art and
sound: no characters, names or items from any film or game.

## Decided with the user
| Question | Decision |
|---|---|
| Camera | Behind the rig, over a rotating flat ground |
| Structure | Wasteland roguelike run: seeded, permadeath |
| Weapons | Random item boxes, better when you are behind; tree points favour and strengthen a preferred weapon |
| Controls | Auto-accelerate; A drifts, B fires |
| A run ends | When the hull is wrecked, or on finishing a race last |
| Races | 3-lap circuits against 3 rivals; every 4th race is a duel with a warlord |
| Carry-over | Nothing but records (furthest race, runs, last seed) |
| Name | Dust 'n Rust (folder and sketch name `DustNRust`: Arduino sketch names can't hold an apostrophe) |

## What the research says
- **Arduboy racers so far.** ArduRacer is a top-down time trial; Motodrome
  Drifter is Super Sprint style, with A to accelerate and B to drift;
  Ard-Drivin and ARDUROAD are straight-road games in the Enduro and OutRun
  family. The search found no Arduboy racer with a rotating ground, item
  boxes or an upgrade tree. (Read from search summaries only: the forum is
  blocked from the build machine, so there may be some it missed.)
- **Lesson from Ard-Drivin's players:** sprites too big for the screen leave
  no room for traffic. Here a rig is at most 24 px wide.
- **Mario Kart:** item odds depend on your place when you open the box. A
  drift charges a boost that fires on release. Speed trades off against
  handling and acceleration.
- **R.C. Pro-Am:** pickups on the track upgrade the car; missiles hit
  forward, bombs behind.
- **Rock n' Roll Racing and Death Rally:** race money buys engine, tyres,
  armour and ammo between races. That loop is what players praise. A review
  complaint about a similar game is upgrades you can't feel, so every point
  here must change something visible.

## Camera test
Three cameras were prototyped and timed on the emulated chip
(`docs/img/camera_views.png`), unoptimised:

| Camera | Drawing time |
|---|---|
| Rotating ground (chosen) | 18.4 ms |
| OutRun-style road | 10.0 ms |
| Top-down | 11.5 ms |

A 30 fps frame is 33.3 ms, so the game runs at 30 fps. The ground is
sampled 64x40 and doubled across to 128 px. In the game its inner loop is
assembly, and a whole race frame with weapons takes 63-66% of the time on
average, 80% at the most.

![The slice](img/slice.png)

## The run
1. Race. The hull carries damage from race to race.
2. Payout in scrap by place, plus scrap picked up on the track and from
   wrecking rivals.
3. Garage: spend scrap on tree points or on hull repair. They compete for
   the same scrap, which is the main decision of the game.
4. Suspend save, then the next race, with tougher rivals.

Every 4th race is a **warlord duel**: one heavily armed rig with a hull bar,
over 3 laps. Beat it to the line or wreck it.

## Driving
- The rig accelerates by itself. Left and right steer; Down brakes.
- **A held in a bend drifts:** tighter turning and a sliding tail. A drift
  charges sparks, and letting go fires a boost.
- After the first play test ("a bit too aggressive in oversteer") the drift
  turns 15% less at full lock and 36% less with the stick let go, holds
  straight when steered against, eases in over 5 frames, and slides about 10
  degrees instead of 29. Only weakening it made bots with a person's reactions
  run wide, so the range between steering with and against it grew.
- Off the road the rig slows down.
- Positions, speeds and angles are integers; no floats.

## Weapons (one held at a time, from item boxes)
B fires forward, or drops behind with Down held. The first play test found it
hard to tell what each does, so a line in the race says it at every pick-up and
names what hit whom, and B on the title or in the garage lists them all.

| Weapon | Effect |
|---|---|
| Harpoon | Straight shot forward; hits hard |
| Hound | Rocket that follows the road to the next rig ahead |
| Spikes | Dropped behind; spins out whoever drives over it |
| Fuel drum | Lobbed ahead or dropped; explodes over an area |
| Nitro | A strong burst of speed |
| Plating | Blocks the next hit, and rams hurt rivals while it lasts |
| Dust storm | Slows every rig ahead of you; only from the back |

Every hit costs hull and spins the rig out, then nothing can hit it for a
second. The player has 10 hull and rivals 6. What the Monte Carlo changed:
straight harpoons hit 13% of the time, so they bend a little (now about 30%),
and rivals run at 82% speed instead of 78%, which keeps the average bot's run
as long as before weapons (race 5.5). The odds are a table of 4
places by 7 weapons (28 bytes of flash).

## Upgrade trees
Three trees, each with a trunk (levels 0-9) and a fork at levels 2, 5 and 8.
Each fork offers two perks and you keep one, so a full build has 9 perks
out of 18. Changed while building: Afterburn became Spike trail (fire behind
you would never be seen), and the first Arsenal fork picks a pair of favourite
weapons.

| Tree | Each trunk level | Fork at 2 | Fork at 5 | Fork at 8 |
|---|---|---|---|---|
| **Engine** (speed) | Top speed, acceleration | Hot start: boost at the flag / Slipstream: faster close behind a rig | Long burn: boosts last longer / Ram: speed hurts what you hit | Redline: faster on a low hull / Spike trail: boosts drop spikes |
| **Chassis** (handling) | Grip, turning, a little hull | Dune tyres: less slowed off the road / Quick sparks: drifts charge faster | Roll cage: shorter spin-outs / Spiked rims: sideswipes hurt | Double drift: a second, bigger boost / Skid plate: immune to spikes |
| **Arsenal** (weapons) | Weapon damage; the preferred weapon comes up more often | Hunter: more harpoons and hounds / Trapper: more spikes and drums | Twin: favourites fire twice / Heavy: they hit harder | Hoarder: hold two items / Scavenger: scrap for every hit |

### What the Monte Carlo settled (average bot, 700 to 1 000 runs)
| Buys | Last race |
|---|---|
| Nothing (before warlords) | 4.0 |
| Every tree evenly | 5.6 |
| Engine only | 5.9 |
| Chassis only | 4.6 |
| Arsenal only | 4.7 |

- An even build costs 243 scrap in all; the average bot earns 13.5 a race.
- Arsenal levels were worth nothing until hits also spun rivals for longer: a
  hit has to win you places, not only hurt.
- The two perks of each fork end up within about 20% of each other.
- Rivals gain 1% of speed a race, 2% from race 10, or the expert bot never
  lost.
- The first warlord wrecked 57% of the bots with an item every 4 seconds. With
  one every 8 seconds and 4% less speed the average bot wins 71% of first
  duels.
- With all bots: novice race 2.4, average 5.6, expert 22.1.

## Circuits
- Each race's circuit comes from the run seed and the race number, so seeds
  can be shared and replayed.
- A ring of 16 control points with random radii, joined by a smooth closed
  curve and painted as road into a 64x64-cell bitmap (512 bytes of RAM).
- The same curve gives waypoints: lap counting, places, rival steering and
  where item boxes go.
- Tests over 3 000 seeds check that every circuit is closed, stays in the
  map, never touches itself and can be finished.

## Rivals
They run the same physics and send the same button presses as the player,
steering for the waypoint ahead. Skill varies by lane choice, corner
braking and drifting. Mild catch-up (a few percent of top speed) keeps the
pack together; the Monte Carlo compares it on and off.

## Budgets
Flash, 28 672 B usable (estimates):

| Part | KB |
|---|---|
| Arduino core, Arduboy2, text | 8.5 |
| Ground, sprites and HUD drawing | 3.5 |
| Circuits, physics, rivals | 4 |
| Weapons and hull | 3 |
| Garage, trees, perks | 3 |
| Art, title, sound, save | 4.5 |
| Spare | 1.5 |

RAM, 2 560 B: screen 1 024, circuit bitmap 512, waypoints 128, rigs and
shots about 200, libraries and the rest about 250. That leaves about 450 B
of stack.

EEPROM: ZabArduMaze uses 0x1B0-0x1D2 and Emberdeep 0x1E0-0x23F. This game
starts at 0x250, so all three keep their saves on one Arduboy.

## Tests (the same kit as the other two games)
- **Desktop unit tests** with sanitizers: circuits, physics, laps, weapons,
  replay of a seed.
- **Sketch sim:** the whole sketch on a mock Arduboy, with screenshots.
- **Emulator:** the real .hex in Ardens: boot, sound, save, a race, frame
  time and stack headroom.
- **Monte Carlo:** novice, average and expert bots play whole runs by
  pressing buttons. It reports how far runs get, placing by race, wins by
  build, damage and win rate by weapon, and lap times. Variants: catch-up on
  and off, item odds, repair price, rival strength.
- Targets to tune against: an average bot reaches race 5 or 6, no single
  tree beats an even build by more than about 25 %, and every weapon is
  worth picking as the preferred one.

## Phases
1. **Setup** (done)**:** tooling from the earlier games, title, seed entry, save.
2. **Drivable slice** (done)**:** one generated circuit, drifting, 3 rivals, laps,
   places. Stop here for a feel check on the Arduboy.
3. **Weapons and hull** (done)**:** item boxes, the 7 weapons, damage, wrecks.
4. **The run** (done)**:** scrap, garage, trees, perks, scaling, suspend save.
5. **Warlords** (done)**.**
6. **Balance and polish** (done for 1.0)**:** Monte Carlo tuning, and the changes
   from the first play test: weapon hints and a calmer drift. Left for later: a
   Monte Carlo dashboard, more wasteland scenery and a sprite for each warlord.

If flash runs out, the first cuts are Spike trail, Skid plate, the Dust storm
and the hills on the horizon.
