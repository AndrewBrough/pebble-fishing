#include "fish.h"

#define MAX_COMMANDS 4
#define MAX_POINTS 8

// A 1x fish is half the size of fish.svg.
#define SIZE_AT_1X_PERCENT 50

// The fish in fish.svg faces left.
#define ART_HEADING (TRIG_MAX_ANGLE / 2)

typedef struct {
  GDrawCommand *command;
  GPoint points[MAX_POINTS];  // As in the resource, but relative to the centre.
  uint8_t num_points;
  uint8_t stroke_width;
  bool has_fill;
} FishPart;

struct FishArt {
  GDrawCommandImage *image;
  int32_t radius;  // Furthest reach of the artwork from its centre. Pond units.
  uint8_t num_parts;
  FishPart parts[MAX_COMMANDS];
};

static int32_t prv_art_percent(uint16_t scale_percent) {
  return scale_percent * SIZE_AT_1X_PERCENT / 100;
}

static int32_t prv_distance_from_centre(GPoint point) {
  const int32_t squared = point.x * point.x + point.y * point.y;
  int32_t distance = 0;
  while (distance * distance < squared) {
    distance++;
  }
  return distance;
}

static bool prv_load_parts(FishArt *art) {
  GDrawCommandList *list = gdraw_command_image_get_command_list(art->image);
  const GSize size = gdraw_command_image_get_bounds_size(art->image);
  const int32_t centre_x = size.w * POND_UNITS_PER_PIXEL / 2;
  const int32_t centre_y = size.h * POND_UNITS_PER_PIXEL / 2;
  const uint32_t num_parts = gdraw_command_list_get_num_commands(list);

  if (num_parts > MAX_COMMANDS) {
    return false;
  }
  art->num_parts = num_parts;

  for (uint32_t i = 0; i < num_parts; i++) {
    FishPart *part = &art->parts[i];
    part->command = gdraw_command_list_get_command(list, i);
    const uint16_t num_points = gdraw_command_get_num_points(part->command);
    if (num_points > MAX_POINTS) {
      return false;
    }
    part->num_points = num_points;
    part->stroke_width = gdraw_command_get_stroke_width(part->command);
    part->has_fill = gdraw_command_get_fill_color(part->command).a != 0;
    for (uint16_t p = 0; p < num_points; p++) {
      const GPoint point = gdraw_command_get_point(part->command, p);
      part->points[p] = GPoint(point.x - centre_x, point.y - centre_y);

      const int32_t reach = prv_distance_from_centre(part->points[p]) +
                            part->stroke_width * POND_UNITS_PER_PIXEL / 2;
      if (reach > art->radius) {
        art->radius = reach;
      }
    }
  }
  return true;
}

FishArt *fish_art_create(void) {
  FishArt *art = calloc(1, sizeof(FishArt));
  if (!art) {
    return NULL;
  }
  art->image = gdraw_command_image_create_with_resource(RESOURCE_ID_FISH);
  if (!art->image || !prv_load_parts(art)) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Could not load the fish artwork");
    fish_art_destroy(art);
    return NULL;
  }
  return art;
}

void fish_art_destroy(FishArt *art) {
  if (!art) {
    return;
  }
  if (art->image) {
    gdraw_command_image_destroy(art->image);
  }
  free(art);
}

int32_t fish_art_radius(const FishArt *art, uint16_t scale_percent) {
  // The extra pixel allows for stroke widths being rounded up when drawn.
  return art->radius * prv_art_percent(scale_percent) / 100 + POND_UNITS_PER_PIXEL;
}

void fish_draw(GContext *ctx, FishArt *art, const Fish *fish, const Theme *theme) {
  const int32_t scale = prv_art_percent(fish->scale_percent);
  const int32_t x = fish->position.x;
  const int32_t y = fish->position.y;
  const int32_t sin = sin_lookup(fish->heading - ART_HEADING);
  const int32_t cos = cos_lookup(fish->heading - ART_HEADING);

  for (uint8_t i = 0; i < art->num_parts; i++) {
    const FishPart *part = &art->parts[i];
    for (uint8_t p = 0; p < part->num_points; p++) {
      const int32_t px = part->points[p].x * scale / 100;
      const int32_t py = part->points[p].y * scale / 100;
      gdraw_command_set_point(part->command, p,
                              GPoint(x + (px * cos - py * sin) / TRIG_MAX_RATIO,
                                     y + (px * sin + py * cos) / TRIG_MAX_RATIO));
    }
    if (part->has_fill) {
      gdraw_command_set_fill_color(part->command, theme->fish_fill);
    }
    if (part->stroke_width) {
      const int32_t width = (part->stroke_width * scale + 50) / 100;
      gdraw_command_set_stroke_color(part->command, theme->fish_stroke);
      gdraw_command_set_stroke_width(part->command, width > 0 ? width : 1);
    }
  }
  gdraw_command_image_draw(ctx, art->image, GPointZero);
}
