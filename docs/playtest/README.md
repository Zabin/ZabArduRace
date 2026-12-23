# Dust 'n Rust: playtest dashboard

Monte Carlo bots on commit `36f28b0`, 2026-12-23: 2,000 runs per bot and per build, 4,000 for the perks. Made by `tools/playtest_report.py`; the raw bot output is in [`raw/`](raw/). The bots steer worse than people do, so use these numbers to compare versions of the game, not to predict how far you will get.

## At a glance

| Bot | Last race (average) | Seconds a race | Time in the sand | Damage taken a race | Rivals wrecked a race | Garage levels bought a run |
|---|---|---|---|---|---|---|
| novice | **2.4** | 95 | 22.7% | 1.7 | 1.01 | 2.2 |
| average | **5.3** | 82 | 9.1% | 3.5 | 1.16 | 8.0 |
| drifter | **6.8** | 77 | 3.2% | 3.5 | 1.29 | 10.8 |
| expert | **22.2** | 61 | 0.1% | 2.2 | 1.74 | 23.7 |

Targets from `CLAUDE.md`: the average bot near race 5.5, and no single upgrade tree more than about 25% above or below an even build.

## How far runs get

![Share of runs still going at each race, per bot](runs_by_race.png)

A run ends when the rig is wrecked or comes last. Every 4th race is a warlord duel. The bots stop after race 30, so the expert's drop at the end is that limit, and its average would be a little higher without it.

## Places, race by race (average bot)

![Average bot's places in races 1 to 10](places_average.png)

| Race | Runs | 1st | 2nd | 3rd | 4th | Wrecked |
|---|---|---|---|---|---|---|
| 1 | 2000 | 56% | 20% | 13% | 8% | 3% |
| 2 | 1767 | 48% | 21% | 12% | 8% | 11% |
| 3 | 1419 | 54% | 16% | 10% | 6% | 13% |
| 4 (duel) | 1140 | 70% | 18% | 0% | 0% | 12% |
| 5 | 793 | 62% | 16% | 8% | 5% | 9% |
| 6 | 679 | 59% | 17% | 10% | 8% | 6% |
| 7 | 584 | 62% | 19% | 10% | 5% | 4% |
| 8 (duel) | 531 | 52% | 30% | 0% | 0% | 18% |
| 9 | 276 | 65% | 21% | 7% | 4% | 3% |
| 12 (duel) | 214 | 56% | 43% | 0% | 0% | 1% |
| 13 | 119 | 66% | 24% | 7% | 3% | 1% |

## Garage builds

![Last race reached by each garage build](builds.png)

| Build | Last race | vs even |
|---|---|---|
| even | 5.3 | +0% |
| engine | 5.3 | +0% |
| chassis | 4.5 | -15% |
| arsenal | 4.4 | -17% |
| none | 3.7 | -30% |

## Perks (average bot)

The last race reached by runs that took each perk, with the number of runs. Perks deeper in a tree are only bought by runs that already got far, so compare each perk with the other side of its fork (the pairs in each row), not down the table.

| Perk | Last race | Runs | Fork partner | Last race | Runs |
|---|---|---|---|---|---|
| hot start | 7.3 | 1292 | slipstream | 7.0 | 1264 |
| long burn | 11.3 | 520 | ram | 11.2 | 470 |
| redline | 14.8 | 139 | spike trail | 17.3 | 171 |
| dune tyres | 7.6 | 1108 | quick sparks | 7.8 | 1090 |
| roll cage | 11.6 | 429 | spiked rims | 12.3 | 405 |
| double drift | 16.4 | 134 | skid plate | 17.2 | 132 |
| hunter | 8.1 | 992 | trapper | 8.3 | 960 |
| twin | 12.9 | 336 | heavy | 12.5 | 366 |
| hoarder | 17.3 | 114 | scavenger | 17.4 | 124 |

## Weapons: hits per use (average bot)

| harpoon | hound | spikes | drum | plating | storm |
|---|---|---|---|---|---|
| 0.31 | 0.65 | 0.74 | 0.68 | 0.38 | 1.83 |

## The bots

- **novice:** reacts after 5 frames, never drifts, often fumbles.
- **average:** 3 frames, drifts half the bends, fumbles now and then.
- **drifter:** drifts every bend with a person's reactions (used to tune drifting).
- **expert:** 1 frame, drifts every bend, no fumbles.

They steer like the rivals, but late and clumsily, use items as the rivals do, and shop in the garage by the build named. Source: `test/montecarlo.cpp`.
