#include "pond.h"

#include "fish.h"

#define MAX_TARGET_TRIES 32

// Fading hides more and more of each 4x4 block of pixels, because the watch
// has too few colours to blend.
#define FADE_MS 500
#define FADE_HIDDEN 16

// A fish and its current swim, from one point to another. Each swim is one
// animation lasting a random interval. A timer then runs while the fish rests,
// which costs no redraws.
typedef struct {
  Pond *pond;
  Fish fish;
  Position from;
  Position to;
  Animation *animation;  // NULL unless swimming.
  AppTimer *rest_timer;  // NULL unless resting.
  uint8_t ripples_hit;   // One bit per ripple id.
  bool caught;           // No longer in the pond.
} Swimmer;

struct Pond {
  const Level *level;
  Layer *layer;
  Art *art;
  ArtBox lure;
  PondBiteHandler bite_handler;  // NULL if there's no lure.
  void *bite_context;
  Swimmer *biter;     // The fish on the lure, or NULL.
  bool hooked;        // The biter can't get away, and the others are hidden.
  Animation *fade;    // NULL unless fading.
  uint8_t fade_from;
  uint8_t fade_to;
  uint8_t fade_level;  // Of every fish but the biter: 0 is solid.
  uint16_t num_swimmers;
  Swimmer swimmers[];
};

static int32_t prv_random_in(Range range) {
  return range.max > range.min ? range.min + rand() % (range.max - range.min + 1) : range.min;
}

static bool prv_chance(uint8_t percent) {
  return rand() % 100 < percent;
}

// Whether a fish at this point is completely on screen, whichever way it faces.
static bool prv_is_in_pond(const Pond *pond, Position point, int32_t radius) {
  const GSize size = layer_get_bounds(pond->layer).size;
  const int32_t half_w = size.w * UNITS_PER_PIXEL / 2;
  const int32_t half_h = size.h * UNITS_PER_PIXEL / 2;
  const int32_t dx = point.x - half_w;
  const int32_t dy = point.y - half_h;
#if defined(PBL_ROUND)
  const int32_t reach = half_w - radius;
  return abs(dx) <= reach && abs(dy) <= reach && dx * dx + dy * dy <= reach * reach;
#else
  return abs(dx) <= half_w - radius && abs(dy) <= half_h - radius;
#endif
}

static Position prv_random_point(const Pond *pond, int32_t radius) {
  const GSize size = layer_get_bounds(pond->layer).size;
  const int32_t w = size.w * UNITS_PER_PIXEL;
  const int32_t h = size.h * UNITS_PER_PIXEL;

  for (int i = 0; i < MAX_TARGET_TRIES; i++) {
    const Position point = { .x = rand() % w, .y = rand() % h };
    if (prv_is_in_pond(pond, point, radius)) {
      return point;
    }
  }
  return (Position) { .x = w / 2, .y = h / 2 };
}

// Picks where to swim next. The pond has no inward corners, so if both ends of
// a swim are in the pond, the whole swim is.
static void prv_choose_target(Swimmer *swimmer) {
  const Pond *pond = swimmer->pond;
  Fish *fish = &swimmer->fish;
  const int32_t radius = fish_radius(pond->art, fish->scale_percent);

  swimmer->from = fish->position;
  for (int i = 0; i < MAX_TARGET_TRIES; i++) {
    const int32_t heading = rand() % TRIG_MAX_ANGLE;
    const int32_t distance = prv_random_in(pond->level->fish_speed) * UNITS_PER_PIXEL;
    const Position target = {
      .x = swimmer->from.x + distance * cos_lookup(heading) / TRIG_MAX_RATIO,
      .y = swimmer->from.y + distance * sin_lookup(heading) / TRIG_MAX_RATIO,
    };
    if (prv_is_in_pond(pond, target, radius)) {
      swimmer->to = target;
      fish->heading = heading;
      return;
    }
  }

  // Nowhere fits, which takes a speed too big for the pond. Swim to any point.
  swimmer->to = prv_random_point(pond, radius);
  fish->heading = atan2_lookup(swimmer->to.y - swimmer->from.y, swimmer->to.x - swimmer->from.x);
}

static void prv_swim_update(Animation *animation, const AnimationProgress progress) {
  Swimmer *swimmer = animation_get_context(animation);
  const Position from = swimmer->from;
  const Position to = swimmer->to;

  swimmer->fish.position = (Position) {
    .x = from.x + (to.x - from.x) * progress / ANIMATION_NORMALIZED_MAX,
    .y = from.y + (to.y - from.y) * progress / ANIMATION_NORMALIZED_MAX,
  };
  layer_mark_dirty(swimmer->pond->layer);
}

static const AnimationImplementation s_swim = { .update = prv_swim_update };

static void prv_fade_update(Animation *animation, const AnimationProgress progress) {
  Pond *pond = animation_get_context(animation);
  pond->fade_level = pond->fade_from + (pond->fade_to - pond->fade_from) * (int32_t)progress /
                                           ANIMATION_NORMALIZED_MAX;
  layer_mark_dirty(pond->layer);
}

static void prv_fade_stopped(Animation *animation, bool finished, void *context) {
  Pond *pond = context;
  pond->fade = NULL;
  pond->fade_level = pond->fade_to;
}

static const AnimationImplementation s_fade = { .update = prv_fade_update };

static void prv_fade(Pond *pond, uint8_t to) {
  const uint8_t from = pond->fade_level;
  animation_unschedule(pond->fade);
  pond->fade_level = from;
  pond->fade_from = from;
  pond->fade_to = to;
  pond->fade = animation_create();
  animation_set_implementation(pond->fade, &s_fade);
  animation_set_duration(pond->fade, FADE_MS);
  animation_set_curve(pond->fade, AnimationCurveLinear);
  animation_set_handlers(pond->fade, (AnimationHandlers) { .stopped = prv_fade_stopped }, pond);
  animation_schedule(pond->fade);
}

static bool prv_touches_lure(const Pond *pond, const Fish *fish) {
  if (!pond->bite_handler) {
    return false;
  }
  const ArtBox box = fish_box(pond->art, fish);
  return art_boxes_overlap(&box, &pond->lure);
}

static bool prv_is_catchable(const Swimmer *swimmer) {
  return prv_touches_lure(swimmer->pond, &swimmer->fish);
}

// Whether a fish is waiting at the lure, or will be when its swim ends.
static bool prv_is_bound_for_lure(const Swimmer *swimmer) {
  Fish fish = swimmer->fish;
  fish.position = swimmer->to;
  return prv_touches_lure(swimmer->pond, &fish);
}

static void prv_bite(Swimmer *swimmer) {
  Pond *pond = swimmer->pond;
  pond->biter = swimmer;
  pond->bite_handler(pond->bite_context);
}

static void prv_swim(Swimmer *swimmer);
static void prv_rest(Swimmer *swimmer);

// Chooses what a fish does next.
static void prv_rest_over(void *context) {
  Swimmer *swimmer = context;
  Pond *pond = swimmer->pond;
  swimmer->rest_timer = NULL;

  if (prv_is_catchable(swimmer)) {
    // One bite at a time, and only by a fish the player can see.
    const bool can_bite = !pond->biter && pond->fade_level == 0;
    if (can_bite && prv_chance(pond->level->bite_rate)) {
      prv_bite(swimmer);
      return;
    }
    if (!prv_chance(pond->level->catchable_move_rate)) {
      prv_rest(swimmer);
      return;
    }
  }
  prv_swim(swimmer);
}

static void prv_rest(Swimmer *swimmer) {
  const Level *level = swimmer->pond->level;
  // A catchable fish chooses again after every interval.
  const int32_t intervals = prv_is_catchable(swimmer) ? 1 : prv_random_in(level->fish_pause);
  const uint32_t duration = intervals * prv_random_in(level->fish_interval);
  swimmer->rest_timer = app_timer_register(duration, prv_rest_over, swimmer);
}

static void prv_swim_stopped(Animation *animation, bool finished, void *context) {
  Swimmer *swimmer = context;
  swimmer->animation = NULL;  // The system frees finished animations.
  if (finished) {
    prv_rest(swimmer);
  }
}

// Swims to the target already chosen.
static void prv_start_swim(Swimmer *swimmer) {
  swimmer->animation = animation_create();
  animation_set_implementation(swimmer->animation, &s_swim);
  animation_set_duration(swimmer->animation, prv_random_in(swimmer->pond->level->fish_interval));
  // Slow down into each turn, then speed up out of it.
  animation_set_curve(swimmer->animation, AnimationCurveEaseInOut);
  animation_set_handlers(swimmer->animation,
                         (AnimationHandlers) { .stopped = prv_swim_stopped }, swimmer);
  animation_schedule(swimmer->animation);
}

static void prv_swim(Swimmer *swimmer) {
  prv_choose_target(swimmer);
  prv_start_swim(swimmer);
}

// Ends the current swim or rest, leaving the fish where it is.
static void prv_interrupt(Swimmer *swimmer) {
  animation_unschedule(swimmer->animation);
  if (swimmer->rest_timer) {
    app_timer_cancel(swimmer->rest_timer);
    swimmer->rest_timer = NULL;
  }
}

static int32_t prv_distance(Position a, Position b) {
  const int32_t dx = a.x - b.x;
  const int32_t dy = a.y - b.y;
  const int32_t squared = dx * dx + dy * dy;
  // Newton's method, starting above the answer.
  int32_t root = abs(dx) + abs(dy);
  while (root * root > squared) {
    root = (root + squared / root) / 2;
  }
  return root;
}

// Drops what the fish is doing and swims a normal distance toward the lure,
// stopping there rather than going past.
static void prv_swim_to_lure(Swimmer *swimmer, Position lure) {
  prv_interrupt(swimmer);

  const Position from = swimmer->fish.position;
  const int32_t to_lure = prv_distance(from, lure);
  const int32_t distance = prv_random_in(swimmer->pond->level->fish_speed) * UNITS_PER_PIXEL;

  swimmer->from = from;
  swimmer->to = lure;
  if (distance < to_lure) {
    swimmer->to = (Position) {
      .x = from.x + (lure.x - from.x) * distance / to_lure,
      .y = from.y + (lure.y - from.y) * distance / to_lure,
    };
  }
  if (to_lure > 0) {
    swimmer->fish.heading = atan2_lookup(lure.y - from.y, lure.x - from.x);
  }
  prv_start_swim(swimmer);
}

Pond *pond_create(const Level *level, Layer *layer) {
  const uint16_t count = level_fish_count(level);
  Pond *pond = calloc(1, sizeof(Pond) + count * sizeof(Swimmer));
  if (!pond) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Not enough memory for %d fish", count);
    return NULL;
  }
  pond->level = level;
  pond->layer = layer;
  pond->art = art_create(RESOURCE_ID_FISH);
  if (!pond->art) {
    free(pond);
    return NULL;
  }

  pond->num_swimmers = count;
  for (uint16_t i = 0; i < count; i++) {
    Swimmer *swimmer = &pond->swimmers[i];
    swimmer->pond = pond;
    swimmer->fish.scale_percent = prv_random_in(level->fish_size);
    swimmer->fish.position =
        prv_random_point(pond, fish_radius(pond->art, swimmer->fish.scale_percent));
  }
  return pond;
}

void pond_destroy(Pond *pond) {
  if (!pond) {
    return;
  }
  pond_stop(pond);
  art_destroy(pond->art);
  free(pond);
}

void pond_start(Pond *pond) {
  for (uint16_t i = 0; i < pond->num_swimmers; i++) {
    Swimmer *swimmer = &pond->swimmers[i];
    if (!swimmer->caught && swimmer != pond->biter && !swimmer->animation &&
        !swimmer->rest_timer) {
      prv_swim(swimmer);
    }
  }
}

void pond_stop(Pond *pond) {
  for (uint16_t i = 0; i < pond->num_swimmers; i++) {
    prv_interrupt(&pond->swimmers[i]);
  }
  animation_unschedule(pond->fade);
}

void pond_set_lure(Pond *pond, ArtBox lure, PondBiteHandler handler, void *context) {
  pond->lure = lure;
  pond->bite_handler = handler;
  pond->bite_context = context;
}

void pond_hook_biter(Pond *pond) {
  if (pond->biter && !pond->hooked) {
    pond->hooked = true;
    prv_fade(pond, FADE_HIDDEN);
  }
}

void pond_remove_biter(Pond *pond) {
  if (!pond->biter) {
    return;
  }
  pond->biter->caught = true;
  pond->biter = NULL;
  if (pond->hooked) {
    pond->hooked = false;
    prv_fade(pond, 0);
  }
  layer_mark_dirty(pond->layer);
}

void pond_ripple_start(Pond *pond, uint8_t id) {
  for (uint16_t i = 0; i < pond->num_swimmers; i++) {
    pond->swimmers[i].ripples_hit &= ~(1 << id);
  }
}

void pond_ripple_spread(Pond *pond, uint8_t id, GPoint lure, int32_t radius) {
  if (pond->hooked) {
    return;  // The other fish have faded away.
  }
  const Position centre = { .x = lure.x * UNITS_PER_PIXEL, .y = lure.y * UNITS_PER_PIXEL };

  for (uint16_t i = 0; i < pond->num_swimmers; i++) {
    Swimmer *swimmer = &pond->swimmers[i];
    if (swimmer->caught || swimmer == pond->biter || (swimmer->ripples_hit & (1 << id)) ||
        prv_distance(swimmer->fish.position, centre) > radius * UNITS_PER_PIXEL) {
      continue;
    }
    swimmer->ripples_hit |= 1 << id;
    // Starting again would only delay the bite of a fish that's already coming.
    if (!prv_is_bound_for_lure(swimmer) && prv_chance(pond->level->lure_affect_rate)) {
      prv_swim_to_lure(swimmer, centre);
    }
  }
}

// Covers part of a fish with water. Nothing else may be drawn there yet.
static void prv_dissolve(const Pond *pond, GBitmap *screen, const Fish *fish) {
  static const uint8_t s_order[4][4] = {
    { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 },
  };
  const int32_t radius = fish_radius(pond->art, fish->scale_percent) / UNITS_PER_PIXEL + 1;
  const int32_t x = fish->position.x / UNITS_PER_PIXEL;
  const int32_t y = fish->position.y / UNITS_PER_PIXEL;
  const int32_t height = gbitmap_get_bounds(screen).size.h;

  for (int32_t row = y - radius; row <= y + radius; row++) {
    if (row < 0 || row >= height) {
      continue;
    }
    const GBitmapDataRowInfo info = gbitmap_get_data_row_info(screen, row);
    const int32_t first = x - radius > info.min_x ? x - radius : info.min_x;
    const int32_t last = x + radius < info.max_x ? x + radius : info.max_x;
    for (int32_t column = first; column <= last; column++) {
      if (s_order[row & 3][column & 3] < pond->fade_level) {
        info.data[column] = pond->level->theme.water.argb;
      }
    }
  }
}

static void prv_draw_others(Pond *pond, GContext *ctx) {
  for (uint16_t i = 0; i < pond->num_swimmers; i++) {
    const Swimmer *swimmer = &pond->swimmers[i];
    if (!swimmer->caught && swimmer != pond->biter) {
      fish_draw(ctx, pond->art, &swimmer->fish, &pond->level->theme);
    }
  }
  if (pond->fade_level == 0) {
    return;
  }

  GBitmap *screen = graphics_capture_frame_buffer(ctx);
  if (!screen) {
    return;
  }
  for (uint16_t i = 0; i < pond->num_swimmers; i++) {
    const Swimmer *swimmer = &pond->swimmers[i];
    if (!swimmer->caught && swimmer != pond->biter) {
      prv_dissolve(pond, screen, &swimmer->fish);
    }
  }
  graphics_release_frame_buffer(ctx, screen);
}

void pond_draw(Pond *pond, GContext *ctx) {
  if (pond->fade_level < FADE_HIDDEN) {
    prv_draw_others(pond, ctx);
  }
  if (pond->biter) {
    fish_draw(ctx, pond->art, &pond->biter->fish, &pond->level->theme);
  }
}
