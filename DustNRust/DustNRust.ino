// Dust 'n Rust: a wasteland combat racer for the Arduboy.
//
//   Left, right  steer (the rig accelerates by itself)
//   Down         brake
//   A            hold in a bend to drift; let go for a boost
//   B (tap)      fire the item held; with down, drop it or fire it backwards
//   B (hold)     pause and map. A there quits the run.
#include "text.h"
#include "weapons.h"
#include "render.h"
#include "feedback.h"
#include "save.h"

RustBoy arduboy;

enum State : uint8_t { ST_TITLE, ST_RACE, ST_PAUSE, ST_RESULT };

static uint8_t state = ST_TITLE;
static uint8_t menu;
static uint16_t seed;
static uint8_t bHeld;       // frames B has been held
static uint8_t timer;       // frames on the result screen
// The title ignores buttons until all are up, so a button still down from
// the last screen doesn't start a run.
static bool titleWait;

static uint16_t randomSeed16() {
  fxSeed(arduboy.frameCount);   // when the button was pressed adds entropy
  uint16_t s = fxRand();
  return s ? s : 1;
}

static void enterRace(uint8_t number) {
  if (number > save.best) save.best = number;
  saveWrite();
  fbReset();
  raceStart(seed, number);
  bHeld = 0;
  state = ST_RACE;
}

static void startRun() {
  save.lastSeed = seed;
  save.runs++;
  enterRace(1);
}

static void toTitle() {
  fbReset();
  fbJingle(JG_TITLE);
  state = ST_TITLE;
  titleWait = true;
}

static void titleInput() {
  if (arduboy.justPressed(UP_BUTTON) && menu > 0) menu--;
  if (arduboy.justPressed(DOWN_BUTTON) && menu < 2) menu++;
  int8_t change = arduboy.justPressed(RIGHT_BUTTON) ? 1 : (arduboy.justPressed(LEFT_BUTTON) ? -1 : 0);
  if (menu == 1 && change) { seed += change; if (!seed) seed += change; }
  if (menu == 2 && change) fbToggleSound();
  if (arduboy.justPressed(A_BUTTON)) {
    if (menu == 0) startRun();
    if (menu == 1) seed = randomSeed16();
    if (menu == 2) fbToggleSound();
  }
  if (arduboy.justPressed(B_BUTTON) && menu == 1 && save.lastSeed) seed = save.lastSeed;
}

static void updateTitle() {
  if (titleWait && !arduboy.buttonsState()) titleWait = false;
  if (!titleWait) titleInput();
  if (state != ST_TITLE) return;   // a run started

  drawLogo();
  arduboy.setCursor(0, 28 + menu * 9);
  arduboy.print('>');
  arduboy.printAt(8, 28, F("START"));
  arduboy.printAt(8, 37, F("SEED  "));
  printHex4(seed);
  arduboy.printAt(8, 46, F("SOUND "));
  arduboy.print(arduboy.audio.enabled() ? F("ON") : F("OFF"));
  if (menu == 1) {
    arduboy.printAt(0, 57, F("<> +-1  A NEW  B LAST"));
  } else {
    arduboy.printAt(0, 57, F("RUNS "));
    arduboy.print(save.runs);
    arduboy.print(F("  BEST RACE "));
    arduboy.print(save.best);
  }
}

// Wrecked, or last.
static bool runOver() { return !kart[0].hull || race.place == KARTS; }

static void updateRace() {
  if (arduboy.pressed(B_BUTTON)) {
    if (++bHeld >= HOLD_PAUSE) {
      race.bHeld = 255;      // so letting go does not fire
      state = ST_PAUSE;
      return;
    }
  } else {
    bHeld = 0;
  }
  uint8_t buttons = arduboy.buttonsState();
#ifdef AUTOPLAY                // the emulator's load test: a bot drives and fights
  buttons = driveBot(0) | botFire(0);
#endif
  if (raceUpdate(buttons) != RACE_ON) {
    fbReset();
    fbJingle(runOver() ? JG_LOSE : JG_WIN);
    timer = 0;
    state = ST_RESULT;
    return;
  }
  drawRace();
}

static void updatePause() {
  drawMap();
  arduboy.printAt(70, 0, F("RACE "));
  arduboy.print(race.number);
  arduboy.printAt(70, 12, F("SEED"));
  arduboy.setCursor(70, 21);
  printHex4(race.runSeed);
  arduboy.printAt(70, 48, F("+A QUIT"));
  if (arduboy.pressed(A_BUTTON)) { toTitle(); return; }
  if (!arduboy.pressed(B_BUTTON)) { bHeld = 0; state = ST_RACE; }
}

static void updateResult() {
  bool out = runOver();
  arduboy.setTextSize(2);
  arduboy.setCursor(0, 0);
  if (out) arduboy.print(F("RUN OVER"));
  else { printPlace(race.place); arduboy.print(F(" PLACE")); }
  arduboy.setTextSize(1);
  arduboy.printAt(0, 22, F("RACE "));
  arduboy.print(race.number);
  if (out) arduboy.print(kart[0].hull ? F("  CAME LAST") : F("  WRECKED"));
  arduboy.printAt(0, 32, F("TIME "));
  printTime(race.time);
  if (race.bestLap) {
    arduboy.printAt(0, 42, F("BEST LAP "));
    printTime(race.bestLap);
  }
  if (timer < 15) { timer++; return; }    // so a held A does not skip this
  arduboy.printAt(0, 56, out ? F("A TITLE  B SAME SEED") : F("A NEXT RACE"));
  if (arduboy.justPressed(A_BUTTON)) {
    if (out) { seed = randomSeed16(); toTitle(); }
    else enterRace(race.number < 255 ? race.number + 1 : 255);
  } else if (out && arduboy.justPressed(B_BUTTON)) {
    startRun();
  }
}

void setup() {
  // begin() without the boot logo; the flashlight (UP held) and the system
  // buttons (B held: sound on/off) are kept.
  arduboy.beginDoFirst();
  arduboy.waitNoButtons();
  arduboy.setFrameRate(FPS);
  fbBegin();
  fxSeed((uint16_t)arduboy.generateRandomSeed());
  saveLoad();
  seed = randomSeed16();
  fbJingle(JG_TITLE);
}

void loop() {
  if (!arduboy.nextFrame()) return;
  arduboy.pollButtons();
  fbFrame();
  arduboy.clear();
  switch (state) {
    case ST_TITLE:  updateTitle(); break;
    case ST_RACE:   updateRace(); break;
    case ST_PAUSE:  updatePause(); break;
    case ST_RESULT: updateResult(); break;
  }
  arduboy.display();
}
