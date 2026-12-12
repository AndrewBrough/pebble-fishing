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
  PondPoint position;      // Centre of the fish.
  int32_t angle;           // 0 to TRIG_MAX_ANGLE, clockwise; 0 is as drawn in fish.svg.
  uint16_t scale_percent;
} Fish;

// The one copy of the fish artwork, shared by every fish on screen.
typedef struct FishArt FishArt;

// Returns NULL if the resource can't be loaded.
FishArt *fish_art_create(void);
void fish_art_destroy(FishArt *art);

// Draws a fish, or nothing if it is outside the view. camera is the pond
// position of the view's top left corner.
void fish_draw(GContext *ctx, FishArt *art, const Fish *fish, const Theme *theme,
               PondPoint camera, GSize view);
