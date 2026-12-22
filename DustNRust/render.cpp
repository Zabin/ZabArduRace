#include "text.h"
#include "race.h"
#include "render.h"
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

// Draws a sprite (width, pages, columns) with its bottom centre at (x, y).
// Each column is black between its top and bottom lit pixels.
static void blit(int16_t x, int8_t y, const uint8_t* s, bool flip) {
  uint8_t w = pgm_read_byte(s), pages = pgm_read_byte(s + 1);
  s += 2;
  x -= w >> 1;
  y -= pages << 3;
  for (uint8_t i = 0; i < w; i++, x++) {
    if (x < 0 || x > 127) continue;
    uint8_t c = flip ? w - 1 - i : i;
    uint16_t bits = pgm_read_byte(s + c);
    if (pages > 1) bits |= (uint16_t)pgm_read_byte(s + w + c) << 8;
    if (!bits) continue;
    uint16_t up = bits, down = bits;       // smear both ways; both = inside
    for (uint8_t k = 8; k; k >>= 1) { up |= up >> k; down |= down << k; }
    uint32_t lit = (uint32_t)bits << (y & 7), mask = (uint32_t)(up & down) << (y & 7);
    uint8_t* p = arduboy.getBuffer() + ((y >> 3) << 7) + x;
    for (uint8_t page = y >> 3; page < 8 && mask; page++, p += 128) {
      *p = (*p & ~(uint8_t)mask) | (uint8_t)lit;
      lit >>= 8;
      mask >>= 8;
    }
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

struct Thing { uint16_t f; uint8_t x; uint8_t kind; };   // kind: rig 0, totem 1, gate post 2
#define MAX_THINGS 14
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

static void drawThings() {
  while (things) {                      // farthest first
    uint8_t far = 0;
    for (uint8_t i = 1; i < things; i++) if (thing[i].f > thing[far].f) far = i;
    Thing t = thing[far];
    thing[far] = thing[--things];
    uint8_t y = HORIZON + DEPTH / t.f - 3;    // the ground row it stands on
    if (y > 64) y = 64;
    if (t.kind == 0) blit(t.x, y, t.f < 2600 ? SPR_RIG : t.f < 5200 ? SPR_RIG_M : SPR_RIG_S, false);
    else if (t.kind == 1) blit(t.x, y, t.f < 5200 ? SPR_TOTEM : SPR_TOTEM_S, false);
    else {                              // the start gate's posts
      uint8_t h = 45000u / t.f + 3;
      if (h > y) h = y;
      arduboy.fillRect(t.x - 1, y - h, 3, h, 1);
      arduboy.fillRect(t.x - 3, y - h, 7, 2, 1);
    }
  }
}

// Something beside the road at waypoint i, this far from the middle.
static void addBeside(uint8_t i, int8_t out, uint8_t kind) {
  const Waypoint a = way[(i - 1) & (WAYPOINTS - 1)], b = way[(i + 1) & (WAYPOINTS - 1)];
  int8_t dx = b.x - a.x, dy = b.y - a.y;     // along the road, 12 to 40 long
  uint8_t len = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
  addThing(wayX(i) - dy * out / len * 100, wayY(i) + dx * out / len * 100, kind);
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

static void drawHud() {
  arduboy.setCursor(0, 0);
  printPlace(race.place);
  arduboy.setCursor(98, 0);
  arduboy.print('L');
  uint8_t lap = kart[0].lap;
  arduboy.print((uint8_t)(lap ? lap : 1));
  arduboy.print(F("/3"));
  if (race.countdown) {
    arduboy.setTextSize(2);
    arduboy.setCursor(59, 4);
    arduboy.print((uint8_t)((race.countdown + FPS - 1) / FPS));
    arduboy.setTextSize(1);
  } else if (race.time < FPS) {
    arduboy.setTextSize(2);
    arduboy.printAt(47, 4, F("GO!"));
    arduboy.setTextSize(1);
  } else if (offRoad(kart[0]) && (arduboy.frameCount & 8)) {
    // Lost in the sand: the way a rival would steer from here.
    uint8_t b = driveBot(0);
    arduboy.printAt(58, 4, b & BTN_LEFT ? F("<<") : b & BTN_RIGHT ? F(">>") : F("GO"));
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
  for (uint8_t i = 1; i < KARTS; i++) addThing(kart[i].x, kart[i].y, 0);
  addBeside(0, 30, 2);
  addBeside(0, -30, 2);
  for (uint8_t k = 0; k < 12; k++) {      // totems on the outside of bends
    uint8_t i = me.wp + k;
    if (!(i & 3) && (i & (WAYPOINTS - 1))) addBeside(i, i & 4 ? 44 : -44, 1);
  }
  drawThings();

  int8_t lean = me.drift ? me.drift : me.steer > 8 ? 1 : me.steer < -8 ? -1 : 0;
  int8_t slide = me.drift * 3;
  uint8_t y = 64 - (offRoad(me) && (arduboy.frameCount & 2) && me.speed > 400);
  if (me.drift && me.charge > 4 && (arduboy.frameCount & 1)) {
    int8_t s = me.charge >= DRIFT_CHARGE ? 15 : 12;
    blit(64 - s, 64, SPR_SPARK, false);
    if (me.charge >= DRIFT_CHARGE) blit(64 + s, 64, SPR_SPARK, true);
  }
  blit(64 + slide, y, lean ? SPR_RIG_TURN : SPR_RIG, lean < 0);
  if (me.boost && (arduboy.frameCount & 1)) {   // flames from the stacks
    arduboy.fillRect(55 + slide, y - 17, 3, 4, 1);
    arduboy.fillRect(70 + slide, y - 17, 3, 4, 1);
  }
  drawHud();
}

void drawMap() {
  for (uint8_t y = 0; y < 64; y++)
    for (uint8_t x = 0; x < 64; x++)
      if (roadMap[(uint16_t)y << 3 | x >> 3] & BIT[x & 7]) arduboy.drawPixel(x, y, 1);
  for (uint8_t i = KARTS; i--;) {
    uint8_t x = kart[i].x >> 10, y = kart[i].y >> 10;
    arduboy.fillRect(x - 1, y - 1, 3, 3, 0);
    if (i || (arduboy.frameCount & 8)) arduboy.drawPixel(x, y, 1);
    if (!i && (arduboy.frameCount & 8)) arduboy.fillRect(x - 1, y - 1, 3, 3, 1);
  }
}

void drawLogo() { arduboy.drawBitmap(0, 0, LOGO, 128, 24, 1); }
