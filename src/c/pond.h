#pragma once

#include <pebble.h>
#include "level.h"

// The fish in a level and how they swim. The pond is exactly one screen.
typedef struct Pond Pond;

// The layer sets the pond's size, and is redrawn whenever a fish moves. Returns
// NULL if there isn't enough memory.
Pond *pond_create(const Level *level, Layer *layer);
void pond_destroy(Pond *pond);

// Fish swim only between these calls, so the watch can rest while the game is
// off screen.
void pond_start(Pond *pond);
void pond_stop(Pond *pond);

void pond_draw(Pond *pond, GContext *ctx);
