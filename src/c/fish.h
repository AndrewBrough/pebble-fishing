#pragma once

#include <pebble.h>
#include "art.h"
#include "level.h"

typedef struct {
  Position position;  // Centre of the fish.
  int32_t heading;    // Where it's going: 0 is right, TRIG_MAX_ANGLE / 4 is down.
  uint16_t scale_percent;
} Fish;

// How far a fish this size can reach from its position, whichever way it faces.
// In 1/8 pixel.
int32_t fish_radius(const Art *art, uint16_t scale_percent);

ArtBox fish_box(const Art *art, const Fish *fish);

void fish_draw(GContext *ctx, Art *art, const Fish *fish, const Theme *theme);
