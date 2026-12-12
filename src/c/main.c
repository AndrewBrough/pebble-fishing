#include <pebble.h>
#include "game.h"
#include "level.h"

static LevelId prv_random_level(void) {
  time_t seconds;
  const uint16_t milliseconds = time_ms(&seconds, NULL);
  srand(seconds * 1000 + milliseconds);
  return rand() % LEVEL_COUNT;
}

int main(void) {
  const LevelId level = prv_random_level();
  APP_LOG(APP_LOG_LEVEL_INFO, "Opening level %d of %d", level + 1, LEVEL_COUNT);
  game_start(level_get(level));
  app_event_loop();
}
