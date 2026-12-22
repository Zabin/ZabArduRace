// LED and sound for the Arduboy. The jingle and effect players are
// Emberdeep's, with note lengths for 30 frames a second.
#include "text.h"
#include <Arduboy2Beep.h>
#include "feedback.h"

static BeepPin1 beep;    // speaker pin 1: effects and jingles
static BeepPin2 beep2;   // speaker pin 2: the low effects

static uint8_t ledFrames, ledR, ledG, ledB;
static uint8_t flash;     // frames of inverted screen left

// ---------------------------------------------------------------- jingles
//
// Short tunes on pin 1, whose timer counts at 1 MHz: a pitch's count is
// 1 000 000 / Hz - 1. PITCH holds the counts for E2 (82 Hz, nE2) up to
// A#4 (nAs4), a semitone apart; each jingle's first byte shifts them
// right, n octaves up.
static const uint16_t PITCH[31] PROGMEM = {
  12134, 11453, 10810, 10203, 9630, 9090, 8580, 8098, 7644, 7214, 6809,
  6427, 6066, 5726, 5404, 5101, 4815, 4544, 4289, 4049, 3821, 3607, 3404,
  3213, 3033, 2862, 2702, 2550, 2407, 2272, 2144 };
enum : uint8_t {
  nE2 = 1, nF2, nFs2, nG2, nGs2, nA2, nAs2, nB2, nC3, nCs3, nD3, nDs3, nE3, nF3, nFs3, nG3,
  nGs3, nA3, nAs3, nB3, nC4, nCs4, nD4, nDs4, nE4, nF4, nFs4, nG4, nGs4, nA4, nAs4 };
// One byte a note, as in old trackers: length (index into LEN) in the top
// 3 bits, pitch (0 = rest) in the low 5. A note sounds for all but its
// last frame, so repeated notes stay apart.
static const uint8_t LEN[8] PROGMEM = { 2, 3, 5, 6, 9, 12, 18, 24 };
#define NT(p, l) (uint8_t)((l) << 5 | (p))
#define RS(l) (uint8_t)((l) << 5)
#define END 0          // (a 2-frame rest is never used)

// The title: a low growl up the E minor chord and back.
static const uint8_t J_TITLE[] PROGMEM = { 1,
  NT(nE2, 2), NT(nE2, 1), NT(nG2, 2), NT(nE2, 1), NT(nB2, 3), NT(nA2, 1), NT(nG2, 2),
  NT(nE2, 1), NT(nD3, 3), NT(nB2, 1), NT(nE3, 5), END };
static const uint8_t J_WIN[] PROGMEM = { 1,
  NT(nE3, 1), NT(nG3, 1), NT(nB3, 1), NT(nE4, 4), RS(1), NT(nD4, 1), NT(nE4, 6), END };
static const uint8_t J_LOSE[] PROGMEM = { 1,
  NT(nE3, 3), NT(nDs3, 3), NT(nD3, 3), NT(nG2, 6), END };
static const uint8_t* const JINGLES[] PROGMEM = { J_TITLE, J_WIN, J_LOSE };
static const uint8_t J_LAP[] PROGMEM = { 1, NT(nB3, 0), NT(nE4, 2), END };

static const uint8_t J_ITEM[] PROGMEM = { 1, NT(nE3, 0), NT(nG3, 0), NT(nB3, 0), NT(nE4, 1), END };

static const uint8_t* jingleP;
static uint8_t jingleLeft, jingleShift;

// ---------------------------------------------------------------- effects
//
// An effect is a pitch that slides by count >> slide each frame, optionally
// with noise or a warble. Each speaker pin plays one at a time. Pin 2's
// timer counts at 62.5 kHz (HZ2), 16 times slower than pin 1's (HZ).
struct Sfx { uint16_t count; int8_t slide; uint8_t frames, mode; };
#define HZ(f) (uint16_t)(1000000UL / (f) - 1)
#define HZ2(f) (uint16_t)(62500UL / (f) - 1)
#define NOISE 1
#define WARBLE 2
#define LOWPIN 4
#define PRI(p) ((p) << 4)   // a busy pin only takes an effect at least as important
enum : uint8_t { SFX_BOOST, SFX_ROAR, SFX_CHARGED, SFX_SKID, SFX_BUMP, SFX_COUNT, SFX_GO,
                 SFX_FIRE, SFX_DROP, SFX_HIT, SFX_HURT, SFX_OOF, SFX_CLANG, SFX_STORM,
                 SFX_BLAST, SFX_CRACKLE, SFX_WARN, SFX_SCRAP, SFX_DENY };
static const Sfx SFX[] PROGMEM = {
  { HZ(400), -3, 9, PRI(2) },                   // boost: a rising whine...
  { HZ2(180), 4, 12, NOISE | LOWPIN | PRI(2) }, // ...over a roar
  { HZ(900), -5, 5, PRI(1) },                   // drift charged: a ping
  { HZ(1500), 3, 2, NOISE | PRI(0) },           // skid
  { HZ2(200), 3, 4, NOISE | LOWPIN | PRI(1) },  // bump: a thud
  { HZ(440), 0, 5, PRI(3) },                    // countdown
  { HZ(880), 0, 14, PRI(3) },                   // the flag
  { HZ(1200), 2, 6, PRI(2) },                   // fire: a falling twang
  { HZ2(400), 3, 4, LOWPIN | PRI(1) },          // drop: a clunk
  { HZ(500), -3, 6, WARBLE | PRI(2) },          // you hit a rival: a rising bray
  { HZ(400), 3, 10, WARBLE | PRI(3) },          // hurt: a falling wail...
  { HZ2(160), 3, 7, NOISE | LOWPIN | PRI(3) },  // ...and a crunch
  { HZ(1100), 6, 9, WARBLE | PRI(3) },          // plating: a ringing clang
  { HZ2(500), 5, 26, NOISE | LOWPIN | PRI(2) }, // storm: a long hiss
  { HZ2(200), 4, 18, NOISE | LOWPIN | PRI(3) }, // blast: a roar...
  { HZ(900), 3, 8, NOISE | PRI(2) },            // ...and its crackle
  { HZ(1500), 0, 2, PRI(1) },                   // warning: a pip
  { HZ(900), -3, 4, PRI(1) },                   // scrap: a chink, rising
  { HZ2(130), 0, 6, LOWPIN | PRI(2) },          // can't pay: a low buzz
};
struct Chan { uint16_t count; int8_t slide; uint8_t left, mode; };
static Chan chan[2];   // speaker pins 1 and 2

static void sfx(uint8_t id) {
  const Sfx* e = &SFX[id];
  uint8_t mode = pgm_read_byte(&e->mode);
  Chan& c = chan[(mode & LOWPIN) != 0];
  if (c.left && (mode >> 4) < (c.mode >> 4)) return;
  c.count = pgm_read_word(&e->count);
  c.slide = (int8_t)pgm_read_byte(&e->slide);
  c.left = pgm_read_byte(&e->frames);
  c.mode = mode;
}

static void jingleStart(const uint8_t* t) {
  jingleShift = pgm_read_byte(t);
  jingleP = t + 1;
  jingleLeft = 0;
  chan[0].left = 0;
}

// One frame of a channel: the count to play now, 0 when it is silent.
static uint16_t chanStep(Chan& c) {
  if (!c.left) return 0;
  c.left--;
  uint16_t n = c.count;
  if (c.mode & NOISE) n = (n >> 1) + (fxRand() & n);
  if ((c.mode & WARBLE) && (c.left & 2)) n -= n >> 2;
  if (c.slide > 0) c.count += c.count >> c.slide;
  else if (c.slide < 0) c.count -= c.count >> -c.slide;
  return n;
}

// Random numbers for effects and new run seeds, separate from the map PRNG
// so effects never change a seeded run. 16-bit xorshift (7, 9, 8), as in
// dungeon.cpp; the state is never zero.
static uint16_t fxState = 0xACE1;
uint16_t fxRand() {
  fxState ^= fxState << 7;
  fxState ^= fxState >> 9;
  fxState ^= fxState << 8;
  return fxState;
}
void fxSeed(uint16_t s) { fxState ^= s; if (!fxState) fxState = 0xACE1; }

static void led(uint8_t r, uint8_t g, uint8_t b, uint8_t frames) {
  ledR = r; ledG = g; ledB = b;
  ledFrames = frames;
}

void fbBegin() { beep.begin(); beep2.begin(); }

void fbReset() {
  ledFrames = flash = 0;
  arduboy.invert(false);
  jingleP = 0;
  chan[0].left = chan[1].left = 0;
  beep.noTone();
  beep2.noTone();
  arduboy.setRGBled(0, 0, 0);
}

void fbBoost() { led(255, 90, 0, 8); sfx(SFX_BOOST); sfx(SFX_ROAR); }
void fbCharged() { led(0, 0, 255, 4); sfx(SFX_CHARGED); }
void fbSkid() { sfx(SFX_SKID); }
void fbBump() { sfx(SFX_BUMP); }
void fbLap() { led(0, 255, 0, 8); jingleStart(J_LAP); }
void fbCount(bool go) {
  if (go) { led(0, 255, 0, 12); sfx(SFX_GO); }
  else { led(255, 0, 0, 6); sfx(SFX_COUNT); }
}
void fbItem() { jingleStart(J_ITEM); }
void fbFire(bool drop) { sfx(drop ? SFX_DROP : SFX_FIRE); }
void fbHit() { led(255, 200, 0, 8); sfx(SFX_HIT); }
void fbHurt() { led(255, 0, 0, 14); sfx(SFX_HURT); sfx(SFX_OOF); }
void fbClang() { led(0, 0, 255, 8); sfx(SFX_CLANG); }
void fbPlate() { fbClang(); }
void fbStorm() { sfx(SFX_STORM); }
void fbBlast() { flash = 2; led(255, 96, 0, 8); sfx(SFX_BLAST); sfx(SFX_CRACKLE); }
void fbScrap() { sfx(SFX_SCRAP); }
void fbBuy() { jingleStart(J_ITEM); }
void fbDeny() { sfx(SFX_DENY); }
void fbWarn() { sfx(SFX_WARN); }
void fbJingle(uint8_t j) { jingleStart((const uint8_t*)pgm_read_ptr(&JINGLES[j])); }

void fbToggleSound() {
  if (arduboy.audio.enabled()) arduboy.audio.off(); else arduboy.audio.on();
  arduboy.audio.saveOnOff();
  beep.noTone();
  beep2.noTone();
}

void fbFrame() {
  beep.timer();
  beep2.timer();
  bool on = arduboy.audio.enabled();
  uint16_t c = 0;
  uint8_t len = 0;
  if (jingleP && !jingleLeft) {
    uint8_t n = pgm_read_byte(jingleP++);
    if (n == END) {
      jingleP = 0;
    } else {
      len = jingleLeft = pgm_read_byte(&LEN[n >> 5]);
      if (n & 31) c = pgm_read_word(&PITCH[(n & 31) - 1]) >> jingleShift;
    }
  }
  if (jingleLeft) jingleLeft--;
  if (uint16_t e = chanStep(chan[0])) { if (on) beep.tone(e, 2); }
  else if (c && on) beep.tone(c, len - 1);
  if (uint16_t e = chanStep(chan[1])) if (on) beep2.tone(e > 1023 ? 1023 : e, 2);


  if (flash) arduboy.invert(--flash);
  if (ledFrames) ledFrames--;
  if (ledFrames) arduboy.setRGBled(ledR, ledG, ledB); else arduboy.setRGBled(0, 0, 0);
}
