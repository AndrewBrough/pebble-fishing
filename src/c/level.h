#pragma once

#include <pebble.h>

// Percentages are whole numbers: 100 means 1x. The watch has no fast floating
// point.

#define FISH_SIZE_DEFAULT { .min = 50, .max = 200 }
#define FISH_DENSITY_DEFAULT 300
#define FISH_SPEED_DEFAULT { .min = 20, .max = 60 }
#define FISH_INTERVAL_DEFAULT { .min = 2000, .max = 4000 }
#define FISH_PAUSE_DEFAULT { .min = 1, .max = 3 }
#define LURE_AFFECT_RATE_DEFAULT 30
#define LURE_COOLDOWN_DEFAULT 3500
#define BITE_RATE_DEFAULT 50
#define CATCHABLE_MOVE_RATE_DEFAULT 10

typedef struct {
  GColor water;
  GColor fish_fill;
  GColor fish_stroke;
} Theme;

// Both ends are included.
typedef struct {
  uint16_t min;
  uint16_t max;
} Range;

typedef struct {
  Theme theme;
  Range fish_size;                // Percent of the base size set in fish.c.
  uint16_t fish_density_percent;  // Fish in the pond; 100 is one fish.
  Range fish_speed;               // Pixels a fish swims in one interval.
  Range fish_interval;            // Milliseconds one swim takes.
  Range fish_pause;               // Intervals a fish rests between swims.
  uint8_t lure_affect_rate;       // Percent chance that a ripple draws a fish it hits.
  uint16_t lure_cooldown;         // Longest wait between bobs, in milliseconds.
  // A fish touching the lure is catchable. After each interval it waits there,
  // it may bite. If it doesn't, it may swim off. Otherwise it waits again.
  uint8_t bite_rate;            // Percent chance of a bite.
  uint8_t catchable_move_rate;  // Percent chance of a swim, if it didn't bite.
} Level;

typedef enum {
  LEVEL_BLUE,
  LEVEL_GREEN,
  LEVEL_PURPLE,
  LEVEL_COUNT,
} LevelId;

const Level *level_get(LevelId id);

// How many fish the level's density puts in its pond.
uint16_t level_fish_count(const Level *level);
