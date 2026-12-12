#include "game.h"

#include <pebble.h>
#include "pond.h"

typedef struct {
  const Level *level;
  Layer *pond_layer;
  Pond *pond;
} Game;

static void prv_pond_update_proc(Layer *layer, GContext *ctx) {
  Game *game = *(Game **)layer_get_data(layer);
  if (game->pond) {
    pond_draw(game->pond, ctx);
  }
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
}

static void prv_window_unload(Window *window) {
  Game *game = window_get_user_data(window);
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
  window_set_window_handlers(window, (WindowHandlers) {
    .load = prv_window_load,
    .appear = prv_window_appear,
    .disappear = prv_window_disappear,
    .unload = prv_window_unload,
  });
  window_stack_push(window, true);
}
