#include <pebble.h>

static Window *s_window;
static TextLayer *s_title_layer;

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);
  const int16_t height = 72;

  s_title_layer = text_layer_create(
      GRect(0, (bounds.size.h - height) / 2, bounds.size.w, height));
  text_layer_set_text(s_title_layer, "Pebble\nFishing");
  text_layer_set_font(s_title_layer, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD));
  text_layer_set_text_alignment(s_title_layer, GTextAlignmentCenter);
  text_layer_set_background_color(s_title_layer, GColorClear);
  text_layer_set_text_color(s_title_layer, GColorWhite);
  layer_add_child(root, text_layer_get_layer(s_title_layer));
}

static void prv_window_unload(Window *window) {
  text_layer_destroy(s_title_layer);
}

static void prv_init(void) {
  s_window = window_create();
  window_set_background_color(s_window, GColorCobaltBlue);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, true);
  APP_LOG(APP_LOG_LEVEL_INFO, "Pebble Fishing started");
}

static void prv_deinit(void) {
  window_destroy(s_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
