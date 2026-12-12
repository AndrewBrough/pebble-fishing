#include "fish.h"

#define MAX_COMMANDS 4
#define MAX_POINTS 8

typedef struct {
  GDrawCommand *command;
  GPoint points[MAX_POINTS];  // As in the resource, but relative to the centre.
  uint8_t num_points;
  uint8_t stroke_width;
  bool has_fill;
} FishPart;

struct FishArt {
  GDrawCommandImage *image;
  int32_t radius;  // Reaches past every edge at 1x, at any angle. Pond units.
  uint8_t num_parts;
  FishPart parts[MAX_COMMANDS];
};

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
  art->radius = centre_x + centre_y;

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

void fish_draw(GContext *ctx, FishArt *art, const Fish *fish, const Theme *theme,
               PondPoint camera, GSize view) {
  const int32_t scale = fish->scale_percent;
  const int32_t x = fish->position.x - camera.x;
  const int32_t y = fish->position.y - camera.y;
  const int32_t radius = art->radius * scale / 100;

  if (x < -radius || x > view.w * POND_UNITS_PER_PIXEL + radius ||
      y < -radius || y > view.h * POND_UNITS_PER_PIXEL + radius) {
    return;
  }

  const int32_t sin = sin_lookup(fish->angle);
  const int32_t cos = cos_lookup(fish->angle);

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
