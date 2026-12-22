// Runs the real sketch (DustNRust.ino) on the desktop against the Arduboy2
// mock, with scripted button presses, and saves screenshots as PGM files.
// Build and run with:  make -C test sim
#include "mock/Arduboy2.h"
#include "mock/EEPROM.h"
#include <stdio.h>
#include <vector>
#include <string>

uint8_t mockButtons, mockLed[3];
bool mockInverted;
int mockTones;
MockEEPROM EEPROM;
Arduboy2* Arduboy2::self;
uint8_t Arduboy2::sBuffer[1024];

long random(long lo, long hi) { return lo + rand() % (hi - lo); }
long random(long hi) { return rand() % hi; }

void Arduboy2::snprintfNum(char* buf, long v) { snprintf(buf, 12, "%ld", v); }

// Tiny 3x5 font: each glyph is 5 rows of 3 bits.
static const char* glyph(char c) {
  switch (c) {
    case '0': return "111101101101111"; case '1': return "010110010010111";
    case '2': return "111001111100111"; case '3': return "111001111001111";
    case '4': return "101101111001001"; case '5': return "111100111001111";
    case '6': return "111100111101111"; case '7': return "111001010010010";
    case '8': return "111101111101111"; case '9': return "111101111001111";
    case 'A': return "010101111101101"; case 'B': return "110101110101110";
    case 'C': return "011100100100011"; case 'D': return "110101101101110";
    case 'E': return "111100110100111"; case 'F': return "111100110100100";
    case 'G': return "011100101101011"; case 'H': return "101101111101101";
    case 'I': return "111010010010111"; case 'J': return "001001001101010";
    case 'K': return "101101110101101"; case 'L': return "100100100100111";
    case 'M': return "101111111101101"; case 'N': return "110101101101101";
    case 'O': return "010101101101010"; case 'P': return "110101110100100";
    case 'Q': return "010101101110011"; case 'R': return "110101110101101";
    case 'S': return "011100010001110"; case 'T': return "111010010010010";
    case 'U': return "101101101101111"; case 'V': return "101101101101010";
    case 'W': return "101101111111101"; case 'X': return "101101010101101";
    case 'Y': return "101101010010010"; case 'Z': return "111001010100111";
    case '>': return "100010001010100"; case '<': return "001010100010001";
    case ':': return "000010000010000"; case '+': return "000010111010000";
    case '-': return "000000111000000"; case '!': return "010010010000010";
    default:  return "000000000000000";
  }
}

void Arduboy2::print(char ch) {
  const char* g = glyph(ch);
  for (int r = 0; r < 5; r++)
    for (int c = 0; c < 3; c++)
      if (g[r * 3 + c] == '1')
        fillRect(cx + 1 * textSize + c * textSize, cy + 1 * textSize + r * textSize, textSize, textSize, WHITE);
  cx += 6 * textSize;
}

#include "../DustNRust/DustNRust.ino"

// ---------------------------------------------------------------- harness

static int shotCount = 0;
static void screenshot(const char* name) {
  char path[128];
  snprintf(path, sizeof(path), "test/shots/%02d_%s.pgm", shotCount++, name);
  FILE* f = fopen(path, "wb");
  if (!f) { printf("cannot write %s\n", path); return; }
  fprintf(f, "P5\n128 64\n255\n");
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 128; x++) fputc(arduboy.lit(x, y) ? 255 : 0, f);
  fclose(f);
}

static void frame(uint8_t buttons) { mockButtons = buttons; loop(); }
static void press(uint8_t b) { frame(b); frame(0); }

#define FAIL(...) do { printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); return 1; } while (0)

int main() {
  srand(1);
  Arduboy2::self = &arduboy;
  setup();
  seed = 0xBEEF;   // fixed seed so screenshots are repeatable
  if (EEPROM.read(SAVE_ADDR) != 'D' || EEPROM.read(SAVE_ADDR + 1) != 'R') FAIL("save not created");
  for (int i = 0; i < 5; i++) frame(0);
  if (!mockTones) FAIL("title tune did not start");
  screenshot("title");
  press(DOWN_BUTTON); press(RIGHT_BUTTON);
  if (seed != 0xBEF0) FAIL("seed +1 gave %04X", seed);
  screenshot("title_seed");
  press(LEFT_BUTTON); press(UP_BUTTON);

  press(B_BUTTON);
  if (state != ST_GUIDE) FAIL("B did not open the weapon list");
  frame(0); screenshot("guide");
  press(A_BUTTON); frame(0);
  if (state != ST_TITLE) FAIL("A did not close the weapon list");
  press(A_BUTTON);
  if (state != ST_RACE || race.runSeed != 0xBEEF) FAIL("A did not start a race");
  if (save.runs != 1 || save.best != 1) FAIL("run not counted");
  for (int i = 0; i < 20; i++) frame(0);
  screenshot("countdown");
  while (race.countdown) frame(0);
  int f = 0, drifts = 0;
  bool paused = false;
  while (state == ST_RACE) {               // the rivals' driver at the wheel
    uint8_t b = driveBot(0);
    static bool tap;
    uint8_t use = tap ? 0 : botFire(0);
    tap = use;
    frame(b | use);
    if (kart[0].spin == SPIN_TIME - 10) screenshot("spin");
    if (kart[0].slow == 60) screenshot("storm");
    if (kart[0].plate == 100) screenshot("plating");
    if (kart[0].drift) drifts++;
    if (f % 150 == 60) screenshot("race");
    if (kart[0].drift && kart[0].charge == DRIFT_CHARGE + 1) screenshot("drift");
    if (kart[0].boost == DRIFT_BOOST - 5) screenshot("boost");
    if (f == 700 && !paused) {
      for (int i = 0; i < HOLD_PAUSE + 9; i++) frame(B_BUTTON);
      if (state != ST_PAUSE) FAIL("holding B did not pause");
      screenshot("pause");
      frame(0);
      if (state != ST_RACE) FAIL("letting go of B did not resume");
      paused = true;
    }
    if (++f > 9000) FAIL("the race never ended");
  }
  if (state != ST_RESULT) FAIL("no result screen");
  for (int i = 0; i < 20; i++) frame(0);
  screenshot("result");
  if (raceLost()) FAIL("the bot lost");
  if (run.race != 2 || run.scrap < 6 || run.hull != kart[0].hull) FAIL("payout: race %d, scrap %d, hull %d", run.race, run.scrap, run.hull);
  press(A_BUTTON);
  if (state != ST_GARAGE) FAIL("no garage");
  run.scrap = 60; run.hull = 7;
  frame(0); screenshot("garage");
  press(A_BUTTON); press(A_BUTTON);           // two engine levels, then a fork
  frame(0); screenshot("fork");
  press(DOWN_BUTTON); press(B_BUTTON);
  if (state != ST_GUIDE) FAIL("B did not open the weapon list at a fork");
  press(B_BUTTON);
  if (state != ST_GARAGE) FAIL("B did not go back to the fork");
  press(A_BUTTON);
  if (!perk(P_SLIPSTREAM) || perk(P_HOTSTART)) FAIL("the fork gave %lX", (unsigned long)perkBits);
  if (run.scrap != 60 - COST_BASE * 2 - 1) FAIL("scrap left %d", run.scrap);
  press(DOWN_BUTTON); press(DOWN_BUTTON); press(DOWN_BUTTON); press(A_BUTTON);
  if (run.hull != 7 + REPAIR_POINTS) FAIL("repair gave %d", run.hull);
  for (uint8_t t = 0; t < TREES; t++) run.level[t] = 5 + t;
  runRefresh();
  frame(0); screenshot("garage");
  // Switched off here, the run is still there.
  Run was = run;
  memset(&run, 0, sizeof(run));
  setup();
  frame(0);
  if (run.magic != RUN_LIVE || run.hull != was.hull || run.picks != was.picks) FAIL("the run was not saved");
  screenshot("continue");
  press(A_BUTTON);
  if (state != ST_GARAGE) FAIL("CONTINUE did not reach the garage");
  press(UP_BUTTON); press(A_BUTTON);
  if (state != ST_RACE || race.number != 2 || save.best != 2) FAIL("no second race");

  // Every weapon, staged for the screenshots.
  while (race.countdown) frame(0);
  for (int i = 0; i < 200; i++) frame(driveBot(0));
  for (uint8_t w = W_HARPOON; w < W_COUNT; w++) {
    weaponsReset();
    for (int i = 0; i < 10; i++) frame(driveBot(0));
    kart[1].x = kart[0].x + cos8(kart[0].ang >> 8) * 18; kart[1].y = kart[0].y + sin8(kart[0].ang >> 8) * 18;
    kart[0].spin = kart[1].spin = 0; kart[1].hull = RIVAL_HULL; kart[0].hull = PLAYER_HULL;
    kart[0].item = w; kart[0].roll = 0;
    note(w, NOTE_GOT);
    frame(0); screenshot("armed");
    frame(B_BUTTON); frame(0);
    if (kart[0].item == w) FAIL("a tap of B did not use weapon %d", w);
    for (int i = 0; i < 4; i++) frame(driveBot(0));
    screenshot("used");
    if (state != ST_RACE) break;
  }

  noteHit(0, 1, W_SPIKES); frame(0); screenshot("hurt");
  noteHit(1, 0, W_HOUND); frame(0); screenshot("hit");

  // A duel: the warlord alone, with its name, its bar and its own items.
  run.race = 4;
  enterRace();
  for (int i = 0; i < 20; i++) frame(0);
  screenshot("warlord");
  while (race.countdown) frame(0);
  for (int i = 0; i < 400 && state == ST_RACE; i++) {
    kart[0].hull = PLAYER_HULL;
    if (i > 60 && i % 90 == 0) {
      kart[1].x = kart[0].x + cos8(kart[0].ang >> 8) * 14; kart[1].y = kart[0].y + sin8(kart[0].ang >> 8) * 14;
      kart[1].wp = kart[0].wp; kart[1].spin = 0;
      frame(driveBot(0)); screenshot("duel");
      hitKart(1, 3, 0);
    }
    frame(driveBot(0));
    if (kart[2].hull || kart[3].hull) FAIL("others in a duel");
  }
  int before = race.scrap;
  kart[1].spin = 0; hitKart(1, 99, 0);
  for (int i = 0; i < 25 && state == ST_RACE; i++) frame(0);
  if (state != ST_RESULT || raceLost() || race.scrap < before + PAY_WARLORD) FAIL("wrecking the warlord: state %d place %d scrap %d", state, race.place, race.scrap);
  for (int i = 0; i < 20; i++) frame(0);
  screenshot("beaten");
  run.race = 5;
  enterRace();
  while (race.countdown) frame(0);

  // Standing on the brake: last place ends the run.
  for (int i = 1; i < KARTS; i++) kart[i].hull = 200;   // the staging above wrecked some
  f = 0;
  while (state == ST_RACE && ++f < 60000) frame(driveBot(0) | DOWN_BUTTON);
  if (state != ST_RESULT || !raceLost()) FAIL("braking came %d, state %d", race.place, state);
  for (int i = 0; i < 20; i++) frame(0);
  screenshot("run_over");
  press(A_BUTTON);
  if (state != ST_TITLE) FAIL("A did not go back to the title");
  if (run.magic) FAIL("a lost run can be continued");

  // Quit from the pause: the A still held must not start a run.
  frame(0); press(A_BUTTON);
  for (int i = 0; i < HOLD_PAUSE + 5; i++) frame(B_BUTTON);
  for (int i = 0; i < 5; i++) frame(A_BUTTON | B_BUTTON);
  if (state != ST_TITLE) FAIL("quit did not reach the title");
  if (run.magic != RUN_LIVE || run.race != 1) FAIL("a run that was quit is lost");

  // Button mashing over several runs, for the sanitizers.
  uint8_t b = 0;
  for (int i = 0; i < 40000; i++) { if (i % 7 == 0) b = rand() & (i % 3 ? 0xF8 : 0xFC); frame(b); }
  printf("sim PASSED (%d frames of drift in the first race)\n", drifts);
}
