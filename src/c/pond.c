#include "pond.h"

#include "fish.h"

#define MAX_TARGET_TRIES 32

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
} Swimmer;

struct Pond {
  const Level *level;
  Layer *layer;
  Art *art;
  uint16_t num_swimmers;
  Swimmer swimmers[];
};

static int32_t prv_random_in(Range range) {
  return range.max > range.min ? range.min + rand() % (range.max - range.min + 1) : range.min;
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

static void prv_swim(Swimmer *swimmer);

static void prv_rest_over(void *context) {
  Swimmer *swimmer = context;
  swimmer->rest_timer = NULL;
  prv_swim(swimmer);
}

static void prv_rest(Swimmer *swimmer) {
  const Level *level = swimmer->pond->level;
  const uint32_t duration = prv_random_in(level->fish_pause) * prv_random_in(level->fish_interval);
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
    if (!pond->swimmers[i].animation && !pond->swimmers[i].rest_timer) {
      prv_swim(&pond->swimmers[i]);
    }
  }
}

void pond_stop(Pond *pond) {
  for (uint16_t i = 0; i < pond->num_swimmers; i++) {
    prv_interrupt(&pond->swimmers[i]);
  }
}

void pond_ripple_start(Pond *pond, uint8_t id) {
  for (uint16_t i = 0; i < pond->num_swimmers; i++) {
    pond->swimmers[i].ripples_hit &= ~(1 << id);
  }
}

void pond_ripple_spread(Pond *pond, uint8_t id, GPoint lure, int32_t radius) {
  const Position centre = { .x = lure.x * UNITS_PER_PIXEL, .y = lure.y * UNITS_PER_PIXEL };

  for (uint16_t i = 0; i < pond->num_swimmers; i++) {
    Swimmer *swimmer = &pond->swimmers[i];
    if ((swimmer->ripples_hit & (1 << id)) ||
        prv_distance(swimmer->fish.position, centre) > radius * UNITS_PER_PIXEL) {
      continue;
    }
    swimmer->ripples_hit |= 1 << id;
    if (rand() % 100 < pond->level->lure_affect_rate) {
      prv_swim_to_lure(swimmer, centre);
    }
  }
}

void pond_draw(Pond *pond, GContext *ctx) {
  for (uint16_t i = 0; i < pond->num_swimmers; i++) {
    fish_draw(ctx, pond->art, &pond->swimmers[i].fish, &pond->level->theme);
  }
}
