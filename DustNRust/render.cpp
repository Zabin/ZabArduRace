#include "text.h"
#include "weapons.h"
#include "render.h"
#include "feedback.h"
#include "sprites.h"
#include "logo.h"

// The view: a horizon at row HORIZON and 40 rows of ground below it. Ground
// row y shows the ground DEPTH / (y + 4) ahead of the camera; one screen
// width there is twice as wide as that distance.
#define HORIZON 24
#define GROUND_H 40
#define DEPTH 62000u
#define CAM_BACK 1440      // the camera's distance behind the rig

static uint16_t camX, camY;
static int8_t camS, camC;

// ---------------------------------------------------------------- sprites

// One column of up to 16 rows, its top at (x, y), black between its top and
// bottom lit pixels.
static void column(int16_t x, int8_t y, uint16_t bits) {
  if (x < 0 || x > 127 || !bits) return;
  uint16_t up = bits, down = bits;         // smear both ways; both = inside
  for (uint8_t k = 8; k; k >>= 1) { up |= up >> k; down |= down << k; }
  uint32_t lit = (uint32_t)bits << (y & 7), mask = (uint32_t)(up & down) << (y & 7);
  uint8_t* p = arduboy.getBuffer() + ((y >> 3) << 7) + x;
  for (uint8_t page = y >> 3; page < 8 && mask; page++, p += 128) {
    *p = (*p & ~(uint8_t)mask) | (uint8_t)lit;
    lit >>= 8;
    mask >>= 8;
  }
}

// Draws a sprite (width, pages, columns) with its bottom centre at (x, y).
static void blit(int16_t x, int8_t y, const uint8_t* s, bool flip) {
  uint8_t w = pgm_read_byte(s), pages = pgm_read_byte(s + 1);
  s += 2;
  x -= w >> 1;
  y -= pages << 3;
  for (uint8_t i = 0; i < w; i++, x++) {
    uint8_t c = flip ? w - 1 - i : i;
    uint16_t bits = pgm_read_byte(s + c);
    if (pages > 1) bits |= (uint16_t)pgm_read_byte(s + w + c) << 8;
    column(x, y, bits);
  }
}

// An 8x8 icon, bottom centre at (x, y); big doubles it.
static void icon(int16_t x, int8_t y, uint8_t i, bool big) {
  const uint8_t* s = ICONS + i * 8;
  x -= big ? 8 : 4;
  y -= big ? 16 : 8;
  for (uint8_t c = 0; c < 8; c++) {
    uint8_t v = pgm_read_byte(s + c);
    if (!big) { column(x++, y, v); continue; }
    uint16_t two = 0;
    for (uint8_t b = 0x80; b; b >>= 1) { two <<= 2; if (v & b) two |= 3; }
    column(x++, y, two);
    column(x++, y, two);
  }
}

// ---------------------------------------------------------------- ground

static const uint8_t BIT[8] = { 1, 2, 4, 8, 16, 32, 64, 128 };   // in RAM, for speed

// One row of ground: 64 samples, 2 px each, from (u, v) in steps of (du, dv).
// m is the row's bit in the screen bytes, a0 and a1 the dither for the left
// and right pixel, far = 0xFF for rows too far away to show the squares.
//
// Sand is dithered in two densities, in squares of a cell, so its movement
// shows; the road is black with a solid kerb where it meets the sand and a
// stone at every other cell. The assembly draws exactly what the C++ below
// it draws (build with -DGROUND_C to compare); it took the CPU load in a
// race from 80% to 59%.
#if defined(__AVR__) && !defined(GROUND_C)
static __attribute__((noinline)) void groundRow(uint8_t* p, uint16_t u, uint16_t v,
    int16_t du, int16_t dv, uint8_t m, uint8_t a0, uint8_t a1, uint8_t far) {
  uint8_t n = 64, t, was = 2;
  asm volatile(
    "1: mov r30, %B[v]           \n"   // Z = roadMap + row * 8 + column / 8
    "   andi r30, 0xFC           \n"
    "   clr r31                  \n"
    "   lsl r30                  \n"
    "   rol r31                  \n"
    "   mov %[t], %B[u]          \n"
    "   swap %[t]                \n"
    "   lsr %[t]                 \n"
    "   andi %[t], 7             \n"
    "   or r30, %[t]             \n"
    "   subi r30, lo8(-(%[map])) \n"
    "   sbci r31, hi8(-(%[map])) \n"
    "   ld %[t], Z               \n"
    "   sbrc %B[u], 4            \n"   // the column's bit to bit 0
    "   swap %[t]                \n"
    "   sbrc %B[u], 3            \n"
    "   lsr %[t]                 \n"
    "   sbrc %B[u], 3            \n"
    "   lsr %[t]                 \n"
    "   sbrc %B[u], 2            \n"
    "   lsr %[t]                 \n"
    "   sbrs %[t], 0             \n"
    "   rjmp 3f                  \n"
    "   mov %[t], %B[u]          \n"   // road: a stone, or a kerb after sand
    "   or %[t], %B[v]           \n"
    "   andi %[t], 7             \n"
    "   cpi %[was], 1            \n"
    "   ldi %[was], 0            \n"
    "   breq 2f                  \n"
    "   tst %[t]                 \n"
    "   breq 2f                  \n"
    "   adiw r26, 2              \n"
    "   rjmp 5f                  \n"
    "2: ld %[t], X               \n"   // both pixels lit
    "   or %[t], %[m]            \n"
    "   st X+, %[t]              \n"
    "   ld %[t], X               \n"
    "   or %[t], %[m]            \n"
    "   st X+, %[t]              \n"
    "   rjmp 5f                  \n"
    "3: tst %[was]               \n"   // sand: a kerb after road
    "   ldi %[was], 1            \n"
    "   breq 2b                  \n"
    "   mov %[t], %B[u]          \n"
    "   eor %[t], %B[v]          \n"
    "   andi %[t], 4             \n"
    "   or %[t], %[far]          \n"
    "   breq 4f                  \n"
    "   ld %[t], X               \n"   // dense
    "   or %[t], %[a0]           \n"
    "   st X+, %[t]              \n"
    "   ld %[t], X               \n"
    "   or %[t], %[a1]           \n"
    "   st X+, %[t]              \n"
    "   rjmp 5f                  \n"
    "4: ld %[t], X               \n"   // sparse
    "   sbrc %[n], 0             \n"
    "   or %[t], %[a0]           \n"
    "   st X, %[t]               \n"
    "   adiw r26, 2              \n"
    "5: add %A[u], %A[du]        \n"
    "   adc %B[u], %B[du]        \n"
    "   add %A[v], %A[dv]        \n"
    "   adc %B[v], %B[dv]        \n"
    "   dec %[n]                 \n"
    "   breq 6f                  \n"
    "   rjmp 1b                  \n"
    "6:                          \n"
    : [p] "+x"(p), [u] "+r"(u), [v] "+r"(v), [n] "+r"(n), [was] "+d"(was), [t] "=&d"(t)
    : [du] "r"(du), [dv] "r"(dv), [m] "r"(m), [a0] "r"(a0), [a1] "r"(a1), [far] "r"(far),
      [map] "i"(roadMap)
    : "r30", "r31", "memory");
}
#else
static void groundRow(uint8_t* p, uint16_t u, uint16_t v,
    int16_t du, int16_t dv, uint8_t m, uint8_t a0, uint8_t a1, uint8_t far) {
  uint8_t was = 2;                                 // 0 road, 1 sand
  for (uint8_t n = 64; n; n--) {
    uint8_t uh = u >> 8, vh = v >> 8;
    if (roadMap[(uint16_t)(vh & 0xFC) << 1 | uh >> 5] & BIT[(uh >> 2) & 7]) {
      if (was == 1 || !((uh | vh) & 7)) { p[0] |= m; p[1] |= m; }
      was = 0;
    } else {
      if (was == 0) { p[0] |= m; p[1] |= m; }
      else if (((uh ^ vh) & 4) | far) { p[0] |= a0; p[1] |= a1; }
      else if (n & 1) p[0] |= a0;
      was = 1;
    }
    p += 2; u += du; v += dv;
  }
}
#endif

static void drawGround() {
  uint8_t* row = arduboy.getBuffer() + (HORIZON / 8) * 128;
  for (uint8_t y = 0; y < GROUND_H; y++) {
    uint16_t z = DEPTH / (y + 4);
    int16_t fx = ((int32_t)z * camC) >> 7, fy = ((int32_t)z * camS) >> 7;
    int16_t du = -(fy >> 5), dv = fx >> 5;
    uint8_t m = 1 << (y & 7);
    groundRow(row, camX + fx - du * 32, camY + fy - dv * 32, du, dv,
              m, y & 1 ? 0 : m, y & 1 ? m : 0, y < 5 ? 0xFF : 0);
    if (m == 0x80) row += 128;
  }
}

// Mesas on the horizon, sliding as the camera turns.
static void drawHorizon(uint8_t dir) {
  uint8_t* p = arduboy.getBuffer() + (HORIZON / 8 - 1) * 128;
  uint8_t i = dir * 3;                 // 256 columns = one turn of the land
  for (uint8_t x = 0; x < 128; x++, i++) {
    int8_t h = (sin8(i * 2) >> 4) + (sin8(i * 5 + 40) >> 5);
    h = h > 5 ? 6 : h > 1 ? 3 : 1;     // stepped, like mesas
    p[x] |= (uint8_t)(0xFF << (8 - h));
  }
}

// ---------------------------------------------------------------- things

// kind: a rig (0 to 3), or one of these. Icons go up from T_ICON.
enum : uint8_t { T_TOTEM = 4, T_POST, T_ICON };
struct Thing { uint16_t f; uint8_t x; uint8_t kind; };
#define MAX_THINGS 18
static Thing thing[MAX_THINGS];
static uint8_t things;

// Adds something standing at a map position, if the camera sees it.
static void addThing(uint16_t x, uint16_t y, uint8_t kind) {
  int16_t dx = x - camX, dy = y - camY;
  int16_t f = ((int32_t)dx * camC + (int32_t)dy * camS) >> 7;
  if (f < 1300 || f > 15000 || things == MAX_THINGS) return;
  int16_t side = ((int32_t)dy * camC - (int32_t)dx * camS) >> 7;
  int32_t sx = 64 + (int32_t)side * 64 / f;
  if (sx < 0 || sx > 127) return;
  Thing& t = thing[things++];
  t.f = f; t.x = sx; t.kind = kind;
}

// A rig close up: leaning, spinning out, plated.
static void drawRig(int16_t x, uint8_t y, const Kart& k, int8_t lean) {
  const uint8_t* s = lean ? SPR_RIG_TURN : SPR_RIG;
  bool flip = lean < 0;
  if (k.spin > SPIN_GRACE) {
    uint8_t p = k.spin >> 2;
    if (p & 1) { s = SPR_RIG_SIDE; flip = p & 2; }
  }
  blit(x, y, s, flip);
  if (k.plate > 40 || (k.plate & 4)) {      // blinks when it runs out
    arduboy.fillRect(x - 15, y - 14, 2, 13, 1);
    arduboy.fillRect(x + 13, y - 14, 2, 13, 1);
    arduboy.fillRect(x - 12, y - 18, 24, 2, 1);
  }
}

static void drawThings() {
  while (things) {                      // farthest first
    uint8_t far = 0;
    for (uint8_t i = 1; i < things; i++) if (thing[i].f > thing[far].f) far = i;
    Thing t = thing[far];
    thing[far] = thing[--things];
    uint8_t y = HORIZON + DEPTH / t.f - 3;    // the ground row it stands on
    if (y > 64) y = 64;
    if (t.kind < KARTS) {
      const Kart& k = kart[t.kind];
      if (k.spin && k.spin <= SPIN_GRACE && (k.spin & 2)) continue;   // blinks
      if (isDuel(race.number)) {            // warlords are a size bigger
        if (t.f < 4200) blit(t.x, y, t.f >= 2600 || (k.spin > SPIN_GRACE && (k.spin & 4)) ? SPR_RIG : SPR_WAR, false);
        else blit(t.x, y, SPR_RIG_M, false);
        if (k.plate) arduboy.fillRect(t.x - 12, y - 19, 24, 2, 1);
        continue;
      }
      if (t.f < 2600) drawRig(t.x, y, k, 0);
      else blit(t.x, y, t.f < 5200 ? SPR_RIG_M : SPR_RIG_S, false);
    }
    else if (t.kind >= T_ICON) icon(t.x, y, t.kind - T_ICON, t.f < 3400);
    else if (t.kind == T_TOTEM) blit(t.x, y, t.f < 5200 ? SPR_TOTEM : SPR_TOTEM_S, false);
    else {                              // the start gate's posts
      uint8_t h = 45000u / t.f + 3;
      if (h > y) h = y;
      arduboy.fillRect(t.x - 1, y - h, 3, h, 1);
      arduboy.fillRect(t.x - 3, y - h, 7, 2, 1);
    }
  }
}

static void addBeside(uint8_t i, int8_t out, uint8_t kind) {
  uint16_t x, y;
  wayBeside(i, out, x, y);
  addThing(x, y, kind);
}

// ---------------------------------------------------------------- HUD

void printPlace(uint8_t p) {
  arduboy.print(p);
  arduboy.print(p == 1 ? F("ST") : p == 2 ? F("ND") : p == 3 ? F("RD") : F("TH"));
}

void printTime(uint16_t frames) {
  uint16_t tenths = frames / (FPS / 10);
  arduboy.print((uint16_t)(tenths / 10));
  arduboy.print('.');
  arduboy.print((uint8_t)(tenths % 10));
}

void printHex4(uint16_t v) {
  for (uint8_t i = 0; i < 4; i++, v <<= 4) {
    uint8_t d = v >> 12;
    arduboy.print((char)(d < 10 ? '0' + d : 'A' - 10 + d));
  }
}

const __FlashStringHelper* warName(uint8_t number) {
  switch (warlord(number)) {
    case 0: return F("GRIND");
    case 1: return F("KENNEL");
    case 2: return F("BULWARK");
    default: return F("SIROCCO");
  }
}

// Name and effect of each weapon, from W_HARPOON on: 19 characters with ": ".
static const char WEAPON_TEXT[] PROGMEM =
  "HARPOON\0FAST SHOT\0"
  "HOUND\0HUNTS AHEAD\0"
  "SPIKES\0LEFT BEHIND\0"
  "DRUM\0THROWN BOMB\0"
  "NITRO\0SPEED BURST\0"
  "PLATING\0BLOCKS HIT\0"
  "STORM\0SLOWS AHEAD";

static void weaponLine(int16_t x, uint8_t y, uint8_t w) {
  arduboy.printAt(x, y, nthText(WEAPON_TEXT, w * 2 - 2));
  arduboy.print(F(": "));
  arduboy.print(nthText(WEAPON_TEXT, w * 2 - 1));
}

void drawGuide() {
  for (uint8_t w = 1; w < W_COUNT; w++) {
    uint8_t y = w * 9 - 9;
    icon(5, y + 8, w - 1, false);
    weaponLine(14, y, w);
  }
}

static void drawHud() {
  arduboy.setCursor(0, 0);
  printPlace(race.place);
  const Kart& me = kart[0];
  // Hull: a bar, 2 px a point.
  uint8_t full = runMaxHull();
  arduboy.fillRect(0, 9, full * 2 + 2, 5, 1);
  arduboy.fillRect(1 + me.hull * 2, 10, (full - me.hull) * 2, 3, 0);
  if (me.item) {
    arduboy.fillRect(57, 0, 14, 12, 1);
    arduboy.fillRect(58, 1, 12, 10, 0);
    uint8_t w = me.roll ? (arduboy.frameCount >> 1) % (W_COUNT - 1) : me.item - 1;
    icon(64, 10, w, false);
    if (race.spare) icon(78, 10, race.spare - 1, false);
  }
  if (race.warn && (race.warn & 2)) {       // something is coming from behind
    arduboy.printAt(40, 54, F("!"));
    arduboy.printAt(83, 54, F("!"));
  }
  arduboy.setCursor(98, 0);
  arduboy.print('L');
  uint8_t lap = kart[0].lap;
  arduboy.print((uint8_t)(lap ? lap : 1));
  arduboy.print(F("/3"));
  if (isDuel(race.number)) {                // the warlord's hull, 30 px in all
    uint8_t left = (uint16_t)kart[1].hull * 30 / warHull(race.number);
    arduboy.fillRect(96, 9, 32, 5, 1);
    arduboy.fillRect(97 + left, 10, 30 - left, 3, 0);
    if (race.countdown > FPS) {
      arduboy.printAt(25, 28, F("WARLORD "));
      arduboy.print(warName(race.number));
    }
  }
  if (race.countdown) {
    arduboy.setTextSize(2);
    arduboy.setCursor(59, 4);
    arduboy.print((uint8_t)((race.countdown + FPS - 1) / FPS));
    arduboy.setTextSize(1);
  } else if (race.time < FPS) {
    arduboy.setTextSize(2);
    arduboy.printAt(47, 4, F("GO!"));
    arduboy.setTextSize(1);
  } else if (race.noteTime) {
    if (race.noteKind == NOTE_GOT) {
      weaponLine(8, 15, race.note);
    } else {
      arduboy.printAt(22, 15, nthText(WEAPON_TEXT, race.note * 2 - 2));
      arduboy.print(race.noteKind == NOTE_HURT ? F(" HIT YOU") : F(" HIT!"));
    }
  } else if (offRoad(kart[0]) && (arduboy.frameCount & 8)) {
    // Lost in the sand: the way a rival would steer from here.
    uint8_t b = driveBot(0);
    arduboy.printAt(58, 14, b & BTN_LEFT ? F("<<") : b & BTN_RIGHT ? F(">>") : F("GO"));
  }
}

// ---------------------------------------------------------------- scenes

void drawRace() {
  const Kart& me = kart[0];
  // The camera looks between where the rig points and where it goes, so a
  // drift shows the rig at an angle.
  uint8_t dir = (me.mov + ((int16_t)(me.ang - me.mov) >> 1)) >> 8;
  camS = sin8(dir);
  camC = cos8(dir);
  camX = me.x - (camC * (CAM_BACK >> 3) >> 4);
  camY = me.y - (camS * (CAM_BACK >> 3) >> 4);

  drawHorizon(dir);
  drawGround();

  things = 0;
  for (uint8_t i = 1; i < KARTS; i++) if (racing(kart[i])) addThing(kart[i].x, kart[i].y, i);
  for (uint8_t i = 0; i < SHOTS; i++) if (shot[i].type) addThing(shot[i].x, shot[i].y, T_ICON + shot[i].type - 1);
  for (uint8_t i = 0; i < BOXES; i++) {
    if (boxTimer[i]) continue;
    uint16_t x, y;
    boxAt(i, x, y);
    addThing(x, y, T_ICON + W_COUNT);
  }
  addBeside(0, 30, T_POST);
  addBeside(0, -30, T_POST);
  for (uint8_t k = 0; k < 12; k++) {      // totems on the outside of bends
    uint8_t i = me.wp + k;
    if (!(i & 3) && (i & (WAYPOINTS - 1))) addBeside(i, i & 4 ? 44 : -44, T_TOTEM);
  }
  drawThings();

  int8_t lean = me.drift ? me.drift : me.steer > 8 ? 1 : me.steer < -8 ? -1 : 0;
  int8_t slide = me.drift * 3;
  uint8_t y = 64 - (offRoad(me) && (arduboy.frameCount & 2) && me.speed > 400);
  uint8_t need = driftNeed();
  if (me.drift && me.charge > 4 && (arduboy.frameCount & 1)) {
    int8_t s = me.charge >= need ? 15 : 12;
    blit(64 - s, 64, SPR_SPARK, false);
    if (me.charge >= need) blit(64 + s, 64, SPR_SPARK, true);
  }
  if (!me.spin || me.spin > SPIN_GRACE || (me.spin & 2)) drawRig(64 + slide, y, me, lean);
  if (me.boost && (arduboy.frameCount & 1)) {   // flames from the stacks
    arduboy.fillRect(55 + slide, y - 17, 3, 4, 1);
    arduboy.fillRect(70 + slide, y - 17, 3, 4, 1);
  }
  if (me.slow)                              // flying dust
    for (uint8_t i = 0; i < 40; i++) {
      uint16_t r = fxRand();
      arduboy.fillRect(r & 127, 14 + ((r >> 8) % 48), 3, 1, 1);
    }
  drawHud();
}

void drawMap() {
  for (uint8_t y = 0; y < 64; y++)
    for (uint8_t x = 0; x < 64; x++)
      if (roadMap[(uint16_t)y << 3 | x >> 3] & BIT[x & 7]) arduboy.drawPixel(x, y, 1);
  for (uint8_t i = KARTS; i--;) {
    if (!racing(kart[i])) continue;
    uint8_t x = kart[i].x >> 10, y = kart[i].y >> 10;
    arduboy.fillRect(x - 1, y - 1, 3, 3, 0);
    if (i || (arduboy.frameCount & 8)) arduboy.drawPixel(x, y, 1);
    if (!i && (arduboy.frameCount & 8)) arduboy.fillRect(x - 1, y - 1, 3, 3, 1);
  }
}

void drawLogo() { arduboy.drawBitmap(0, 0, LOGO, 128, 24, 1); }
