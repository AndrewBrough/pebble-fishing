#pragma once

#include <pebble.h>

// Positions are in 1/8 pixel, the unit PDC images use, so slow things can move
// by less than a pixel per frame.
#define UNITS_PER_PIXEL 8

typedef struct {
  int32_t x;
  int32_t y;
} Position;

// One copy of a PDC resource, which can be drawn many times at any size, angle
// and colour.
typedef struct Art Art;

typedef struct {
  Position centre;
  int32_t angle;  // Clockwise, 0 to TRIG_MAX_ANGLE.
  int32_t scale_percent;
  GColor fill;    // Replaces the colour of every filled shape.
  GColor stroke;  // Replaces the colour of every line.
} ArtStyle;

// The rectangle a drawn piece of art fills, turned to the angle it's drawn at.
typedef struct {
  Position centre;
  int32_t angle;
  int32_t half_width;  // In 1/8 pixel, like the position.
  int32_t half_height;
} ArtBox;

// Returns NULL if the resource can't be loaded.
Art *art_create(uint32_t resource_id);
void art_destroy(Art *art);

// How far the art can reach from its centre at any angle, in 1/8 pixel.
int32_t art_radius(const Art *art, int32_t scale_percent);

ArtBox art_box(const Art *art, Position centre, int32_t angle, int32_t scale_percent);
bool art_boxes_overlap(const ArtBox *a, const ArtBox *b);

void art_draw(GContext *ctx, Art *art, const ArtStyle *style);
