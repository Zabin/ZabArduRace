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
