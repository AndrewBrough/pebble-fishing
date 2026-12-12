#include "art.h"

#define MAX_COMMANDS 4
#define MAX_POINTS 8

typedef struct {
  GDrawCommand *command;
  GPoint points[MAX_POINTS];  // As in the resource, but relative to the centre.
  uint8_t num_points;
  uint8_t stroke_width;
  bool has_fill;
} ArtPart;

struct Art {
  GDrawCommandImage *image;
  int32_t radius;  // Furthest reach from the centre, in 1/8 pixel.
  uint8_t num_parts;
  ArtPart parts[MAX_COMMANDS];
};

static int32_t prv_distance_from_centre(GPoint point) {
  const int32_t squared = point.x * point.x + point.y * point.y;
  int32_t distance = 0;
  while (distance * distance < squared) {
    distance++;
  }
  return distance;
}

static bool prv_load_parts(Art *art) {
  GDrawCommandList *list = gdraw_command_image_get_command_list(art->image);
  const GSize size = gdraw_command_image_get_bounds_size(art->image);
  const int32_t centre_x = size.w * UNITS_PER_PIXEL / 2;
  const int32_t centre_y = size.h * UNITS_PER_PIXEL / 2;
  const uint32_t num_parts = gdraw_command_list_get_num_commands(list);

  if (num_parts > MAX_COMMANDS) {
    return false;
  }
  art->num_parts = num_parts;

  for (uint32_t i = 0; i < num_parts; i++) {
    ArtPart *part = &art->parts[i];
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
                            part->stroke_width * UNITS_PER_PIXEL / 2;
      if (reach > art->radius) {
        art->radius = reach;
      }
    }
  }
  return true;
}

Art *art_create(uint32_t resource_id) {
  Art *art = calloc(1, sizeof(Art));
  if (!art) {
    return NULL;
  }
  art->image = gdraw_command_image_create_with_resource(resource_id);
  if (!art->image || !prv_load_parts(art)) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Could not load art resource %d", (int)resource_id);
    art_destroy(art);
    return NULL;
  }
  return art;
}

void art_destroy(Art *art) {
  if (!art) {
    return;
  }
  if (art->image) {
    gdraw_command_image_destroy(art->image);
  }
  free(art);
}

int32_t art_radius(const Art *art, int32_t scale_percent) {
  // The extra pixel allows for stroke widths being rounded up when drawn.
  return art->radius * scale_percent / 100 + UNITS_PER_PIXEL;
}

ArtBox art_box(const Art *art, Position centre, int32_t angle, int32_t scale_percent) {
  const GSize size = gdraw_command_image_get_bounds_size(art->image);
  return (ArtBox) {
    .centre = centre,
    .angle = angle,
    .half_width = size.w * UNITS_PER_PIXEL * scale_percent / 200,
    .half_height = size.h * UNITS_PER_PIXEL * scale_percent / 200,
  };
}

// Whether a line along one of a's sides fits between the boxes.
static bool prv_side_separates(const ArtBox *a, const ArtBox *b) {
  const int32_t dx = b->centre.x - a->centre.x;
  const int32_t dy = b->centre.y - a->centre.y;
  const int32_t sin = sin_lookup(a->angle);
  const int32_t cos = cos_lookup(a->angle);
  // The gap between the centres, measured along a's width and height.
  const int32_t across = abs(dx * cos + dy * sin) / TRIG_MAX_RATIO;
  const int32_t down = abs(dy * cos - dx * sin) / TRIG_MAX_RATIO;

  // How far b reaches in those directions.
  const int32_t turn_sin = abs(sin_lookup(b->angle - a->angle));
  const int32_t turn_cos = abs(cos_lookup(b->angle - a->angle));
  const int32_t reach_across =
      (b->half_width * turn_cos + b->half_height * turn_sin) / TRIG_MAX_RATIO;
  const int32_t reach_down =
      (b->half_width * turn_sin + b->half_height * turn_cos) / TRIG_MAX_RATIO;

  return across > a->half_width + reach_across || down > a->half_height + reach_down;
}

bool art_boxes_overlap(const ArtBox *a, const ArtBox *b) {
  return !prv_side_separates(a, b) && !prv_side_separates(b, a);
}

void art_draw(GContext *ctx, Art *art, const ArtStyle *style) {
  const int32_t scale = style->scale_percent;
  const int32_t sin = sin_lookup(style->angle);
  const int32_t cos = cos_lookup(style->angle);

  for (uint8_t i = 0; i < art->num_parts; i++) {
    const ArtPart *part = &art->parts[i];
    for (uint8_t p = 0; p < part->num_points; p++) {
      const int32_t x = part->points[p].x * scale / 100;
      const int32_t y = part->points[p].y * scale / 100;
      gdraw_command_set_point(part->command, p,
                              GPoint(style->centre.x + (x * cos - y * sin) / TRIG_MAX_RATIO,
                                     style->centre.y + (x * sin + y * cos) / TRIG_MAX_RATIO));
    }
    if (part->has_fill) {
      gdraw_command_set_fill_color(part->command, style->fill);
    }
    if (part->stroke_width) {
      const int32_t width = (part->stroke_width * scale + 50) / 100;
      gdraw_command_set_stroke_color(part->command, style->stroke);
      gdraw_command_set_stroke_width(part->command, width > 0 ? width : 1);
    }
  }
  gdraw_command_image_draw(ctx, art->image, GPointZero);
}
