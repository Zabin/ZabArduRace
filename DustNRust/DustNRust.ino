// Dust 'n Rust: a wasteland combat racer for the Arduboy.
//
//   Left, right  steer (the rig accelerates by itself)
//   Down         brake
//   A            hold in a bend to drift; let go for a boost
//   B (tap)      fire the item held; with down, drop it or fire it backwards
//   B (title, garage) what each weapon does
//   B (hold)     pause and map. A there quits; the title can go on with the run.
#include "text.h"
#include "weapons.h"
#include "render.h"
#include "feedback.h"
#include "save.h"
#include "garage.h"

RustBoy arduboy;

enum State : uint8_t { ST_TITLE, ST_RACE, ST_PAUSE, ST_RESULT, ST_GARAGE, ST_GUIDE };

static uint8_t state = ST_TITLE;
enum Row : uint8_t { M_CONTINUE, M_START, M_SEED, M_SOUND };
static uint8_t menu = M_START;
static uint8_t guideFrom;   // the state the weapon list goes back to
static uint16_t seed;
static uint8_t bHeld;       // frames B has been held
static uint8_t timer;       // frames on the result screen
static uint8_t earned;      // scrap from the last race
// The title ignores buttons until all are up, so a button still down from
// the last screen doesn't start a run.
static bool titleWait;

static uint16_t randomSeed16() {
  fxSeed(arduboy.frameCount);   // when the button was pressed adds entropy
  uint16_t s = fxRand();
  return s ? s : 1;
}

// The next race of the run. A race left halfway (quit, or switched off)
// starts again from the garage before it.
static void enterRace() {
  if (run.race > save.best) save.best = run.race;
  saveWrite();
  runWrite();
  fbReset();
  raceStart(run.seed, run.race);
  bHeld = 0;
  state = ST_RACE;
}

static void startRun() {
  save.lastSeed = seed;
  save.runs++;
  runNew(seed);
  enterRace();
}

static void toGarage() {
  garageEnter();
  state = ST_GARAGE;
}

static void toTitle() {
  fbReset();
  fbJingle(JG_TITLE);
  state = ST_TITLE;
  menu = run.magic ? M_CONTINUE : M_START;
  titleWait = true;
}

static void openGuide() {
  guideFrom = state;
  state = ST_GUIDE;
}

static void titleInput() {
  if (arduboy.justPressed(UP_BUTTON) && menu > (run.magic ? M_CONTINUE : M_START)) menu--;
  if (arduboy.justPressed(DOWN_BUTTON) && menu < M_SOUND) menu++;
  int8_t change = arduboy.justPressed(RIGHT_BUTTON) ? 1 : (arduboy.justPressed(LEFT_BUTTON) ? -1 : 0);
  if (menu == M_SEED && change) { seed += change; if (!seed) seed += change; }
  if (menu == M_SOUND && change) fbToggleSound();
  if (arduboy.justPressed(A_BUTTON)) {
    if (menu == M_CONTINUE) toGarage();
    if (menu == M_START) startRun();
    if (menu == M_SEED) seed = randomSeed16();
    if (menu == M_SOUND) fbToggleSound();
  }
  if (arduboy.justPressed(B_BUTTON)) {
    if (menu != M_SEED) openGuide();
    else if (save.lastSeed) seed = save.lastSeed;
  }
}

static void updateTitle() {
  if (titleWait && !arduboy.buttonsState()) titleWait = false;
  if (!titleWait) titleInput();
  if (state != ST_TITLE) return;   // a run started, or the weapon list

  drawLogo();
  arduboy.setCursor(0, 25 + menu * 8);
  arduboy.print('>');
  if (run.magic) {
    arduboy.printAt(8, 25, F("CONTINUE RACE "));
    arduboy.print(run.race);
  }
  arduboy.printAt(8, 33, F("NEW RUN"));
  arduboy.printAt(8, 41, F("SEED  "));
  printHex4(seed);
  arduboy.printAt(8, 49, F("SOUND "));
  arduboy.print(arduboy.audio.enabled() ? F("ON") : F("OFF"));
  if (menu == M_SEED) {
    arduboy.printAt(0, 57, F("<> +-1  A NEW  B LAST"));
  } else {
    arduboy.printAt(68, 49, F("B WEAPONS"));
    arduboy.printAt(0, 57, F("RUNS "));
    arduboy.print(save.runs);
    arduboy.print(F("  BEST RACE "));
    arduboy.print(save.best);
  }
}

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
    bool out = raceLost();
    fbJingle(out ? JG_LOSE : JG_WIN);
    if (out) run.magic = 0;             // the run is gone for good
    else earned = runPay(race.place, race.scrap, kart[0].hull);
    runWrite();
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
  bool out = raceLost();
  arduboy.setTextSize(2);
  arduboy.setCursor(0, 0);
  if (out) arduboy.print(F("RUN OVER"));
  else { printPlace(race.place); arduboy.print(F(" PLACE")); }
  arduboy.setTextSize(1);
  arduboy.printAt(0, 18, F("RACE "));
  arduboy.print(race.number);
  arduboy.print(F("  "));
  if (!kart[0].hull) arduboy.print(F("WRECKED"));
  else if (isDuel(race.number)) { arduboy.print(warName(race.number)); arduboy.print(out ? F(" WON") : F(" BEATEN")); }
  else if (out) arduboy.print(F("CAME LAST"));
  arduboy.printAt(0, 27, F("TIME "));
  printTime(race.time);
  if (race.bestLap) {
    arduboy.printAt(0, 36, F("BEST LAP "));
    printTime(race.bestLap);
  }
  if (!out) {
    arduboy.printAt(0, 45, F("SCRAP +"));
    arduboy.print(earned);
  }
  if (timer < 15) { timer++; return; }    // so a held A does not skip this
  arduboy.printAt(0, 56, out ? F("A TITLE  B SAME SEED") : F("A GARAGE"));
  if (arduboy.justPressed(A_BUTTON)) {
    if (out) { seed = randomSeed16(); toTitle(); }
    else toGarage();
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
  toTitle();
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
    case ST_GARAGE:
      if (garageUpdate()) enterRace();
      else if (arduboy.justPressed(B_BUTTON)) openGuide();
      break;
    case ST_GUIDE:
      drawGuide();
      if (arduboy.justPressed(A_BUTTON) || arduboy.justPressed(B_BUTTON)) state = guideFrom;
      break;
  }
  arduboy.display();
}
