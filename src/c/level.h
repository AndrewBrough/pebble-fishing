#pragma once

#include <pebble.h>

// Level values are whole-number percentages: 100 means 1x. The watch has no
// fast floating point.

#define SIZE_RANGE_DEFAULT { .min_percent = 50, .max_percent = 200 }
#define FISH_DENSITY_DEFAULT 100
#define POND_SIZE_DEFAULT 5

typedef struct {
  GColor water;
  GColor fish_fill;
  GColor fish_stroke;
} Theme;

typedef struct {
  uint16_t min_percent;
  uint16_t max_percent;
} SizeRange;

typedef struct {
  Theme theme;
  SizeRange size_range;           // Fish scale; 100 is the size of fish.svg.
  uint16_t fish_density_percent;  // 100 is one fish per screen of pond.
  uint8_t pond_size;              // Pond width and height, in screens.
} Level;

typedef enum {
  LEVEL_BLUE,
  LEVEL_GREEN,
  LEVEL_PURPLE,
  LEVEL_COUNT,
} LevelId;

const Level *level_get(LevelId id);

// How many fish the level's density puts in its pond.
uint32_t level_fish_count(const Level *level);
