#pragma once

#include "level.h"

// Opens the game on the given level. The level must stay valid while the game
// is open; levels from level_get() always do.
void game_start(const Level *level);
