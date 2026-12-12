#include "fish.h"

// A 1x fish is half the size of fish.svg.
#define SIZE_AT_1X_PERCENT 50

// The fish in fish.svg faces left.
#define ART_HEADING (TRIG_MAX_ANGLE / 2)

static int32_t prv_art_percent(uint16_t scale_percent) {
  return scale_percent * SIZE_AT_1X_PERCENT / 100;
}

int32_t fish_radius(const Art *art, uint16_t scale_percent) {
  return art_radius(art, prv_art_percent(scale_percent));
}

ArtBox fish_box(const Art *art, const Fish *fish) {
  return art_box(art, fish->position, fish->heading - ART_HEADING,
                 prv_art_percent(fish->scale_percent));
}

void fish_draw(GContext *ctx, Art *art, const Fish *fish, const Theme *theme) {
  art_draw(ctx, art, &(ArtStyle) {
    .centre = fish->position,
    .angle = fish->heading - ART_HEADING,
    .scale_percent = prv_art_percent(fish->scale_percent),
    .fill = theme->fish_fill,
    .stroke = theme->fish_stroke,
  });
}
