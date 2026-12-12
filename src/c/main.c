#include <pebble.h>
#include "game.h"
#include "level.h"

int main(void) {
  game_start(level_get(LEVEL_DEFAULT));
  app_event_loop();
}
