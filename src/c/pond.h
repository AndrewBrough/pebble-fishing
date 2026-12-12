#pragma once

#include <pebble.h>
#include "art.h"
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

// A ripple spreading from the lure. Each one hits each fish once, as it passes
// the fish's centre, and may draw it toward the lure. Ids are 0 to 7; start
// makes an id ready to use again.
void pond_ripple_start(Pond *pond, uint8_t id);
void pond_ripple_spread(Pond *pond, uint8_t id, GPoint lure, int32_t radius);

// Puts a lure in the pond. Fish may then bite it, which calls the handler. The
// fish stays there, and no other can bite, until pond_remove_biter().
typedef void (*PondBiteHandler)(void *context);
void pond_set_lure(Pond *pond, ArtBox lure, PondBiteHandler handler, void *context);

// Fades away every fish except the one that bit.
void pond_hook_biter(Pond *pond);

// Takes the fish that bit out of the pond for good, and fades in any others
// that were hidden.
void pond_remove_biter(Pond *pond);

void pond_draw(Pond *pond, GContext *ctx);
