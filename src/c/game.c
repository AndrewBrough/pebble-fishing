#include "game.h"

#include <pebble.h>
#include "lure.h"
#include "pond.h"

typedef struct {
  const Level *level;
  Layer *pond_layer;
  Pond *pond;
  Lure *lure;
  Recognizer *tap;
} Game;

static void prv_pond_update_proc(Layer *layer, GContext *ctx) {
  Game *game = *(Game **)layer_get_data(layer);
  if (game->pond) {
    pond_draw(game->pond, ctx);
  }
  if (game->lure) {
    lure_draw(game->lure, ctx);
  }
}

static void prv_bob(Window *window) {
  Game *game = window_get_user_data(window);
  if (game->lure) {
    lure_bob(game->lure);
  }
}

static void prv_tap_handler(const Recognizer *recognizer, RecognizerEvent event) {
  if (event == RecognizerEvent_Completed) {
    // The SDK can't hand us the user data given to a recognizer. Only the top
    // window gets taps, so that window is the game.
    prv_bob(window_stack_get_top_window());
  }
}

static void prv_select_handler(ClickRecognizerRef recognizer, void *context) {
  prv_bob(context);
}

// Touch can be turned off in the watch's settings, so SELECT works too.
static void prv_click_config_provider(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_handler);
}

static void prv_window_load(Window *window) {
  Game *game = window_get_user_data(window);
  Layer *root = window_get_root_layer(window);

  window_set_background_color(window, game->level->theme.water);

  game->pond_layer = layer_create_with_data(layer_get_bounds(root), sizeof(Game *));
  *(Game **)layer_get_data(game->pond_layer) = game;
  layer_set_update_proc(game->pond_layer, prv_pond_update_proc);
  layer_add_child(root, game->pond_layer);

  game->pond = pond_create(game->level, game->pond_layer);
  game->lure = lure_create(game->pond_layer, game->pond);

  // Gestures only reach an app that opts in. Turning off the bridge for this
  // window then stops the system turning them into button presses.
  app_touch_navigation_enable(true);
  window_set_touch_bridge_disabled(window, true);
  game->tap = tap_recognizer_create(prv_tap_handler, NULL);
  window_attach_recognizer(window, game->tap);
}

static void prv_window_appear(Window *window) {
  Game *game = window_get_user_data(window);
  if (game->pond) {
    pond_start(game->pond);
  }
}

static void prv_window_disappear(Window *window) {
  Game *game = window_get_user_data(window);
  if (game->pond) {
    pond_stop(game->pond);
  }
  if (game->lure) {
    lure_stop(game->lure);
  }
}

static void prv_window_unload(Window *window) {
  Game *game = window_get_user_data(window);
  // The docs say the window destroys its recognizers, but SDK 4.44 leaks them.
  window_detach_recognizer(window, game->tap);
  recognizer_destroy(game->tap);
  lure_destroy(game->lure);
  pond_destroy(game->pond);
  layer_destroy(game->pond_layer);
  free(game);
  window_destroy(window);
}

void game_start(const Level *level) {
  Game *game = calloc(1, sizeof(Game));
  if (!game) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Not enough memory to start the level");
    return;
  }
  game->level = level;

  Window *window = window_create();
  window_set_user_data(window, game);
  window_set_click_config_provider_with_context(window, prv_click_config_provider, window);
  window_set_window_handlers(window, (WindowHandlers) {
    .load = prv_window_load,
    .appear = prv_window_appear,
    .disappear = prv_window_disappear,
    .unload = prv_window_unload,
  });
  window_stack_push(window, true);
}
