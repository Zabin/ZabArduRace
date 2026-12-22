// The garage between races: levels, repairs, and the perk picked at a fork.
#include "text.h"
#include "race.h"
#include "render.h"
#include "feedback.h"
#include "garage.h"

static const char TREE_TEXT[] PROGMEM = "ENGINE\0CHASSIS\0ARSENAL";
static const char TRUNK_TEXT[] PROGMEM = "SPEED\0GRIP, HULL\0DAMAGE";
// Name and effect of each perk, in Perk order; 21 characters fit a line.
static const char PERK_TEXT[] PROGMEM =
  "HOT START\0BOOST AT THE FLAG\0"
  "SLIPSTREAM\0FASTER BEHIND A RIG\0"
  "LONG BURN\0BOOSTS LAST LONGER\0"
  "RAM\0BOOSTED RAMS HURT\0"
  "REDLINE\0FASTER ON HALF A HULL\0"
  "SPIKE TRAIL\0BOOSTS DROP SPIKES\0"
  "DUNE TYRES\0LESS SLOW IN THE SAND\0"
  "QUICK SPARKS\0DRIFTS CHARGE SOONER\0"
  "ROLL CAGE\0SHORTER SPIN-OUTS\0"
  "SPIKED RIMS\0SIDESWIPES HURT\0"
  "DOUBLE DRIFT\0LONG DRIFT, BIG BOOST\0"
  "SKID PLATE\0SPIKES CAN'T HURT YOU\0"
  "HUNTER\0MORE HARPOONS, HOUNDS\0"
  "TRAPPER\0MORE SPIKES AND DRUMS\0"
  "TWIN\0FAVOURITES FIRE TWICE\0"
  "HEAVY\0FAVOURITES HIT HARDER\0"
  "HOARDER\0HOLD TWO ITEMS\0"
  "SCAVENGER\0SCRAP FOR EVERY HIT";

enum Row : uint8_t { ROW_HULL = TREES, ROW_RACE, ROWS };
static uint8_t cursor;
static uint8_t forkTree = TREES;      // the tree whose perk is being picked
static uint8_t side;

// The n-th string of a table of strings that end in a 0.
static const __FlashStringHelper* text(const char* p, uint8_t n) {
  while (n) if (!pgm_read_byte(p++)) n--;
  return (const __FlashStringHelper*)p;
}

void garageEnter() { cursor = 0; forkTree = TREES; }

static void fork() {
  arduboy.setCursor(0, 0);
  arduboy.print(text(TREE_TEXT, forkTree));
  arduboy.print(F(": PICK ONE"));
  uint8_t first = (forkTree * 6 + runFork(forkTree) * 2) * 2;
  for (uint8_t i = 0; i < 2; i++) {
    uint8_t y = 14 + i * 22;
    if (i == side) arduboy.printAt(0, y, F(">"));
    arduboy.printAt(8, y, text(PERK_TEXT, first + i * 2));
    arduboy.printAt(0, y + 9, text(PERK_TEXT, first + i * 2 + 1));
  }
  arduboy.printAt(0, 57, F("A PICK"));
  if (arduboy.justPressed(UP_BUTTON) || arduboy.justPressed(DOWN_BUTTON)) side ^= 1;
  if (arduboy.justPressed(A_BUTTON)) {
    runPick(forkTree, side);
    runWrite();
    fbBuy();
    forkTree = TREES;
  }
}

static void cost(uint8_t y, uint8_t c) {
  arduboy.setCursor(c < 10 ? 116 : 110, y);
  arduboy.print(c);
}

bool garageUpdate() {
  if (forkTree < TREES) { fork(); return false; }

  arduboy.printAt(0, 0, F("GARAGE"));
  arduboy.printAt(68, 0, F("SCRAP "));
  arduboy.print(run.scrap);
  for (uint8_t t = 0; t < TREES; t++) {
    uint8_t y = 10 + t * 9;
    arduboy.printAt(6, y, text(TREE_TEXT, t));
    for (uint8_t l = 1; l <= TREE_MAX; l++) {     // taller where a perk is
      uint8_t up = l % 3 == 2 ? 2 : 0, x = 46 + l * 6;
      arduboy.fillRect(x, y + 2 - up, 5, 5 + up, 1);
      if (l > run.level[t]) arduboy.fillRect(x + 1, y + 3 - up, 3, 3 + up, 0);
    }
    uint8_t c = runCost(t);
    if (c) cost(y, c);
  }
  arduboy.printAt(6, 37, F("HULL"));
  arduboy.setCursor(52, 37);
  arduboy.print(run.hull);
  arduboy.print('/');
  arduboy.print(runMaxHull());
  if (run.hull < runMaxHull()) cost(37, 1);
  arduboy.printAt(6, 46, F("RACE "));
  arduboy.print(run.race);
  if (isDuel(run.race)) { arduboy.print(F(": ")); arduboy.print(warName(run.race)); }
  arduboy.printAt(0, 10 + cursor * 9, F(">"));

  arduboy.setCursor(0, 57);
  if (cursor < TREES) {
    // Takes turns: what a level gives, then each perk held in this tree.
    uint8_t f = 0;
    while (f < FORKS && run.level[cursor] >= FORK_LEVEL(f)) f++;
    uint8_t show = (arduboy.frameCount >> 5) % (f + 1);
    if (show) {
      uint8_t fork = cursor * FORKS + show - 1;
      arduboy.print(text(PERK_TEXT, (fork * 2 + (run.picks >> fork & 1)) * 2));
    } else {
      arduboy.print(text(TRUNK_TEXT, cursor));
      if (f < FORKS) {
        arduboy.print(F(", PERK AT "));
        arduboy.print((uint8_t)FORK_LEVEL(f));
      }
    }
  } else {
    arduboy.print(cursor == ROW_HULL ? F("A MENDS 2 POINTS") : F("A DRIVES ON"));
  }

  if (arduboy.justPressed(UP_BUTTON)) cursor = cursor ? cursor - 1 : ROWS - 1;
  if (arduboy.justPressed(DOWN_BUTTON)) cursor = cursor < ROWS - 1 ? cursor + 1 : 0;
  if (!arduboy.justPressed(A_BUTTON)) return false;
  if (cursor == ROW_RACE) return true;
  if (cursor == ROW_HULL ? !runRepair() : !runBuy(cursor)) { fbDeny(); return false; }
  fbBuy();
  if (cursor < TREES && runFork(cursor) < FORKS) {
    forkTree = cursor;                // saved once the perk is picked
    side = 0;
  } else {
    runWrite();
  }
  return false;
}
