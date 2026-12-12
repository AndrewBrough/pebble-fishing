#include "level.h"

// Use the GColor names, not GColorFromHEX. Our hex values are the "sunlight"
// values from the Pebble colour picker, and GColorFromHEX turns those into a
// different colour.
static const Level s_levels[LEVEL_COUNT] = {
    [LEVEL_BLUE] = {
        .theme = {
            .water = {.argb = GColorElectricUltramarineARGB8}, // Sunlight 2F6BCC
            .fish_fill = {.argb = GColorOxfordBlueARGB8},      // Sunlight 001E41
            .fish_stroke = {.argb = GColorBlackARGB8},         // Sunlight 000000
        },
        .fish_size = FISH_SIZE_DEFAULT,
        .fish_density_percent = FISH_DENSITY_DEFAULT,
        .fish_speed = FISH_SPEED_DEFAULT,
        .fish_interval = FISH_INTERVAL_DEFAULT,
        .fish_pause = FISH_PAUSE_DEFAULT,
        .lure_affect_rate = LURE_AFFECT_RATE_DEFAULT,
    },
    [LEVEL_GREEN] = {
        .theme = {
            .water = {.argb = GColorScreaminGreenARGB8},
            .fish_fill = {.argb = GColorMintGreenARGB8},
            .fish_stroke = {.argb = GColorBlackARGB8},
        },
        .fish_size = FISH_SIZE_DEFAULT,
        .fish_density_percent = FISH_DENSITY_DEFAULT,
        .fish_speed = FISH_SPEED_DEFAULT,
        .fish_interval = FISH_INTERVAL_DEFAULT,
        .fish_pause = FISH_PAUSE_DEFAULT,
        .lure_affect_rate = LURE_AFFECT_RATE_DEFAULT,
    },
    [LEVEL_PURPLE] = {
        .theme = {
            .water = {.argb = GColorVividVioletARGB8},
            .fish_fill = {.argb = GColorLavenderIndigoARGB8},
            .fish_stroke = {.argb = GColorBlackARGB8},
        },
        .fish_size = FISH_SIZE_DEFAULT,
        .fish_density_percent = FISH_DENSITY_DEFAULT,
        .fish_speed = FISH_SPEED_DEFAULT,
        .fish_interval = FISH_INTERVAL_DEFAULT,
        .fish_pause = FISH_PAUSE_DEFAULT,
        .lure_affect_rate = LURE_AFFECT_RATE_DEFAULT,
    },
};

const Level *level_get(LevelId id)
{
  return &s_levels[id < LEVEL_COUNT ? id : LEVEL_BLUE];
}

uint16_t level_fish_count(const Level *level)
{
  return level->fish_density_percent / 100;
}
