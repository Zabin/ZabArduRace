// Desktop stand-in for feedback.cpp: counts events instead of playing them.
#include "../DustNRust/feedback.h"
int fbBoosts, fbBumps, fbLaps, fbCounts, fbGos;
void fbBoost() { fbBoosts++; }
void fbCharged() {}
void fbSkid() {}
void fbBump() { fbBumps++; }
void fbLap() { fbLaps++; }
void fbCount(bool go) { if (go) fbGos++; else fbCounts++; }
void fbJingle(uint8_t) {}
void fbItem() {}
void fbFire(bool) {}
void fbHit() {}
void fbHurt() {}
void fbClang() {}
void fbPlate() {}
void fbStorm() {}
void fbBlast() {}
void fbWarn() {}
void fbScrap() {}
void fbBuy() {}
void fbDeny() {}
