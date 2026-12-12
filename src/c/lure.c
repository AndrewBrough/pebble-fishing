#include "lure.h"

// How a bob changes the lure's size: down, up a little too far, then back.
#define BOB_LOW_PERCENT 70
#define BOB_HIGH_PERCENT 115
#define BOB_DOWN_MS 120
#define BOB_UP_MS 180
#define BOB_SETTLE_MS 120
#define BOB_MS (BOB_DOWN_MS + BOB_UP_MS + BOB_SETTLE_MS)

// Ripples grow at a steady speed until they have left the screen.
#define RIPPLE_PIXELS_PER_SECOND 80
// They thin out on the way, reaching the end width by the nearest screen edge.
#define RIPPLE_START_WIDTH 3
#define RIPPLE_END_WIDTH 1
#define MAX_RIPPLES 6  // The pond allows up to 8.

typedef struct {
  Lure *lure;
  int32_t radius;        // In pixels.
  Animation *animation;  // NULL unless this ripple is on screen.
} Ripple;

struct Lure {
  Layer *layer;
  Pond *pond;
  Art *art;
  int32_t scale_percent;
  Animation *bob;  // NULL unless bobbing.
  bool hidden;
  Ripple ripples[MAX_RIPPLES];
  uint8_t next_ripple;
};

static GPoint prv_centre(const Lure *lure) {
  const GSize size = layer_get_bounds(lure->layer).size;
  return GPoint(size.w / 2, size.h / 2);
}

static Position prv_position(const Lure *lure) {
  const GPoint centre = prv_centre(lure);
  return (Position) { .x = centre.x * UNITS_PER_PIXEL, .y = centre.y * UNITS_PER_PIXEL };
}

// The distance from the lure to the furthest visible point.
static int32_t prv_ripple_max_radius(const Lure *lure) {
  const GPoint centre = prv_centre(lure);
#if defined(PBL_ROUND)
  return centre.x + RIPPLE_END_WIDTH;
#else
  // Never less than the true diagonal: the longer side plus half the shorter.
  const int32_t longer = centre.x > centre.y ? centre.x : centre.y;
  const int32_t shorter = centre.x > centre.y ? centre.y : centre.x;
  return longer + shorter / 2 + RIPPLE_END_WIDTH;
#endif
}

static int32_t prv_between(int32_t from, int32_t to, int32_t elapsed, int32_t duration) {
  return from + (to - from) * elapsed / duration;
}

static int32_t prv_ripple_width(const Lure *lure, int32_t radius) {
  const GPoint centre = prv_centre(lure);
  const int32_t edge = centre.x < centre.y ? centre.x : centre.y;
  if (radius >= edge) {
    return RIPPLE_END_WIDTH;
  }
  // Widths are whole pixels, so each one gets an equal share of the distance.
  return RIPPLE_START_WIDTH - radius * (RIPPLE_START_WIDTH - RIPPLE_END_WIDTH + 1) / edge;
}

static void prv_bob_update(Animation *animation, const AnimationProgress progress) {
  Lure *lure = animation_get_context(animation);
  const int32_t ms = progress * BOB_MS / ANIMATION_NORMALIZED_MAX;

  if (ms < BOB_DOWN_MS) {
    lure->scale_percent = prv_between(100, BOB_LOW_PERCENT, ms, BOB_DOWN_MS);
  } else if (ms < BOB_DOWN_MS + BOB_UP_MS) {
    lure->scale_percent =
        prv_between(BOB_LOW_PERCENT, BOB_HIGH_PERCENT, ms - BOB_DOWN_MS, BOB_UP_MS);
  } else {
    lure->scale_percent =
        prv_between(BOB_HIGH_PERCENT, 100, ms - BOB_DOWN_MS - BOB_UP_MS, BOB_SETTLE_MS);
  }
  layer_mark_dirty(lure->layer);
}

static void prv_bob_stopped(Animation *animation, bool finished, void *context) {
  Lure *lure = context;
  lure->bob = NULL;  // The system frees stopped animations.
  lure->scale_percent = 100;
}

static void prv_ripple_update(Animation *animation, const AnimationProgress progress) {
  Ripple *ripple = animation_get_context(animation);
  Lure *lure = ripple->lure;
  ripple->radius = prv_ripple_max_radius(lure) * progress / ANIMATION_NORMALIZED_MAX;
  if (lure->pond) {
    pond_ripple_spread(lure->pond, ripple - lure->ripples, prv_centre(lure), ripple->radius);
  }
  layer_mark_dirty(lure->layer);
}

static void prv_ripple_stopped(Animation *animation, bool finished, void *context) {
  Ripple *ripple = context;
  ripple->animation = NULL;
}

static const AnimationImplementation s_bob = { .update = prv_bob_update };
static const AnimationImplementation s_ripple = { .update = prv_ripple_update };

static Animation *prv_animate(const AnimationImplementation *implementation, uint32_t duration,
                              AnimationStoppedHandler stopped, void *context) {
  Animation *animation = animation_create();
  animation_set_implementation(animation, implementation);
  animation_set_duration(animation, duration);
  animation_set_curve(animation, AnimationCurveLinear);
  animation_set_handlers(animation, (AnimationHandlers) { .stopped = stopped }, context);
  animation_schedule(animation);
  return animation;
}

Lure *lure_create(Layer *layer, Pond *pond) {
  Lure *lure = calloc(1, sizeof(Lure));
  if (!lure) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Not enough memory for the lure");
    return NULL;
  }
  lure->layer = layer;
  lure->pond = pond;
  lure->scale_percent = 100;
  lure->art = art_create(RESOURCE_ID_LURE);
  if (!lure->art) {
    free(lure);
    return NULL;
  }
  for (int i = 0; i < MAX_RIPPLES; i++) {
    lure->ripples[i].lure = lure;
  }
  return lure;
}

void lure_destroy(Lure *lure) {
  if (!lure) {
    return;
  }
  lure_stop(lure);
  art_destroy(lure->art);
  free(lure);
}

void lure_bob(Lure *lure) {
  // A tap during a bob starts it again.
  animation_unschedule(lure->bob);
  lure->bob = prv_animate(&s_bob, BOB_MS, prv_bob_stopped, lure);

  // With every ripple in use, the next one is the oldest and largest.
  Ripple *ripple = &lure->ripples[lure->next_ripple];
  lure->next_ripple = (lure->next_ripple + 1) % MAX_RIPPLES;
  animation_unschedule(ripple->animation);
  ripple->radius = 0;
  if (lure->pond) {
    pond_ripple_start(lure->pond, ripple - lure->ripples);
  }
  ripple->animation =
      prv_animate(&s_ripple, prv_ripple_max_radius(lure) * 1000 / RIPPLE_PIXELS_PER_SECOND,
                  prv_ripple_stopped, ripple);
}

void lure_stop(Lure *lure) {
  animation_unschedule(lure->bob);
  for (int i = 0; i < MAX_RIPPLES; i++) {
    animation_unschedule(lure->ripples[i].animation);
  }
}

void lure_set_hidden(Lure *lure, bool hidden) {
  lure->hidden = hidden;
  layer_mark_dirty(lure->layer);
}

ArtBox lure_box(const Lure *lure) {
  return art_box(lure->art, prv_position(lure), 0, 100);
}

void lure_draw(Lure *lure, GContext *ctx) {
  const GPoint centre = prv_centre(lure);

  graphics_context_set_stroke_color(ctx, GColorWhite);
  for (int i = 0; i < MAX_RIPPLES; i++) {
    const int32_t radius = lure->ripples[i].radius;
    if (lure->ripples[i].animation && radius > 0) {
      // A full arc, because graphics_draw_circle() can't draw even widths.
      graphics_context_set_stroke_width(ctx, prv_ripple_width(lure, radius));
      const int32_t size = radius * 2 + 1;
      graphics_draw_arc(ctx, GRect(centre.x - radius, centre.y - radius, size, size),
                        GOvalScaleModeFitCircle, 0, TRIG_MAX_ANGLE);
    }
  }

  if (lure->hidden) {
    return;
  }
  art_draw(ctx, lure->art, &(ArtStyle) {
    .centre = prv_position(lure),
    .scale_percent = lure->scale_percent,
    .fill = GColorClear,
    .stroke = GColorBlack,
  });
}
