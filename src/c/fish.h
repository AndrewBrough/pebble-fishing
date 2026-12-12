#pragma once

#include <pebble.h>
#include "level.h"

// Pond positions are in 1/8 pixel, the same unit as the fish artwork, so slow
// fish can move by less than a pixel per frame.
#define POND_UNITS_PER_PIXEL 8

typedef struct {
  int32_t x;
  int32_t y;
} PondPoint;

typedef struct {
  PondPoint position;  // Centre of the fish.
  int32_t heading;     // Where it's going: 0 is right, TRIG_MAX_ANGLE / 4 is down.
  uint16_t scale_percent;
} Fish;

// The one copy of the fish artwork, shared by every fish on screen.
typedef struct FishArt FishArt;

// Returns NULL if the resource can't be loaded.
FishArt *fish_art_create(void);
void fish_art_destroy(FishArt *art);

// How far the artwork can reach from a fish's position, whichever way the fish
// faces. In pond units.
int32_t fish_art_radius(const FishArt *art, uint16_t scale_percent);

void fish_draw(GContext *ctx, FishArt *art, const Fish *fish, const Theme *theme);
