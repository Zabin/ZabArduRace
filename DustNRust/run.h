// A run: the scrap, the hull and the three upgrade trees that carry over from
// race to race. Pure C++. The whole struct is the suspended save.
#pragma once
#include "config.h"

enum Tree : uint8_t { ENGINE, CHASSIS, ARSENAL, TREES };
#define TREE_MAX 9            // levels
#define FORKS 3               // a perk to pick at levels 2, 5 and 8
#define FORK_LEVEL(f) (2 + 3 * (f))

// Two a fork, tree by tree: a perk is tree * 6 + fork * 2 + side.
enum Perk : uint8_t {
  P_HOTSTART, P_SLIPSTREAM, P_LONGBURN, P_RAM, P_REDLINE, P_TRAIL,
  P_DUNE, P_SPARKS, P_CAGE, P_RIMS, P_DOUBLE, P_SKID,
  P_HUNTER, P_TRAPPER, P_TWIN, P_HEAVY, P_HOARDER, P_SCAVENGER,
  PERKS
};

struct Run {
  uint8_t magic;              // RUN_LIVE while there is a run to go on with
  uint8_t race;               // the next race, 1 = the first
  uint16_t seed;
  uint8_t scrap;
  uint8_t hull;
  uint8_t level[TREES];
  uint16_t picks;             // a bit a fork (tree * 3 + fork): the side taken
};
#define RUN_LIVE 0xA7
extern Run run;
extern uint32_t perkBits;     // the perks held; runRefresh() works them out

// With a constant perk this is a single bit test.
inline bool perk(Perk p) { return perkBits & (1UL << p); }

void runNew(uint16_t seed);
void runRefresh();                     // after loading, buying or picking
uint8_t runMaxHull();
uint8_t runCost(uint8_t tree);         // scrap for its next level; 0 = full
bool runBuy(uint8_t tree);             // true if it was paid for
bool runRepair();                      // REPAIR_POINTS of hull for 1 scrap
uint8_t runFork(uint8_t tree);         // the fork this level opens, or FORKS
void runPick(uint8_t tree, uint8_t side);
uint8_t runPay(uint8_t place, uint8_t found, uint8_t hull);   // after a race; returns the scrap earned
