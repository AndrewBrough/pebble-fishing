#include "game.h"

#include <pebble.h>
#include "fish.h"

typedef struct {
  const Level *level;
  Layer *pond_layer;
  FishArt *fish_art;
  PondPoint camera;  // Pond position of the screen's top left corner.
  Fish fish;         // Just one for now; spawning comes later.
} Game;

static void prv_pond_update_proc(Layer *layer, GContext *ctx) {
  Game *game = *(Game **)layer_get_data(layer);
  if (game->fish_art) {
    fish_draw(ctx, game->fish_art, &game->fish, &game->level->theme, game->camera,
              layer_get_bounds(layer).size);
  }
}

static void prv_window_load(Window *window) {
  Game *game = window_get_user_data(window);
  Layer *root = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(root);
  const Level *level = game->level;

  const PondPoint pond_centre = {
    .x = level->pond_size * bounds.size.w * POND_UNITS_PER_PIXEL / 2,
    .y = level->pond_size * bounds.size.h * POND_UNITS_PER_PIXEL / 2,
  };
  game->camera = (PondPoint) {
    .x = pond_centre.x - bounds.size.w * POND_UNITS_PER_PIXEL / 2,
    .y = pond_centre.y - bounds.size.h * POND_UNITS_PER_PIXEL / 2,
  };
  game->fish = (Fish) { .position = pond_centre, .scale_percent = 100 };
  game->fish_art = fish_art_create();

  window_set_background_color(window, level->theme.water);

  game->pond_layer = layer_create_with_data(bounds, sizeof(Game *));
  *(Game **)layer_get_data(game->pond_layer) = game;
  layer_set_update_proc(game->pond_layer, prv_pond_update_proc);
  layer_add_child(root, game->pond_layer);

  APP_LOG(APP_LOG_LEVEL_INFO, "Level started: pond %dx%d px, camera %d,%d, room for %d fish",
          level->pond_size * bounds.size.w, level->pond_size * bounds.size.h,
          (int)game->camera.x / POND_UNITS_PER_PIXEL,
          (int)game->camera.y / POND_UNITS_PER_PIXEL, (int)level_fish_count(level));
}

static void prv_window_unload(Window *window) {
  Game *game = window_get_user_data(window);
  layer_destroy(game->pond_layer);
  fish_art_destroy(game->fish_art);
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
    .unload = prv_window_unload,
  });
  window_stack_push(window, true);
}
