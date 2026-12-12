#include "level.h"

// Use the GColor names, not GColorFromHEX. Our hex values are the "sunlight"
// values from the Pebble colour picker, and GColorFromHEX turns those into a
// different colour.
static const Level s_levels[LEVEL_COUNT] = {
  [LEVEL_BLUE] = {
    .theme = {
      .water = { .argb = GColorElectricUltramarineARGB8 },  // Sunlight 2F6BCC
      .fish_fill = { .argb = GColorOxfordBlueARGB8 },       // Sunlight 001E41
      .fish_stroke = { .argb = GColorBlackARGB8 },          // Sunlight 000000
    },
    .size_range = SIZE_RANGE_DEFAULT,
    .fish_density_percent = FISH_DENSITY_DEFAULT,
    .pond_size = POND_SIZE_DEFAULT,
  },
  [LEVEL_GREEN] = {
    .theme = {
      .water = { .argb = GColorScreaminGreenARGB8 },
      .fish_fill = { .argb = GColorMintGreenARGB8 },
      .fish_stroke = { .argb = GColorBlackARGB8 },
    },
    .size_range = SIZE_RANGE_DEFAULT,
    .fish_density_percent = FISH_DENSITY_DEFAULT,
    .pond_size = POND_SIZE_DEFAULT,
  },
  [LEVEL_PURPLE] = {
    .theme = {
      .water = { .argb = GColorShockingPinkARGB8 },
      .fish_fill = { .argb = GColorRichBrilliantLavenderARGB8 },
      .fish_stroke = { .argb = GColorBlackARGB8 },
    },
    .size_range = SIZE_RANGE_DEFAULT,
    .fish_density_percent = FISH_DENSITY_DEFAULT,
    .pond_size = POND_SIZE_DEFAULT,
  },
};

const Level *level_get(LevelId id) {
  return &s_levels[id < LEVEL_COUNT ? id : LEVEL_BLUE];
}

uint32_t level_fish_count(const Level *level) {
  return (uint32_t)level->pond_size * level->pond_size * level->fish_density_percent / 100;
}
