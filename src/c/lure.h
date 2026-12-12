#pragma once

#include <pebble.h>

// The lure in the middle of the screen, and the ripples it makes.
typedef struct Lure Lure;

// The lure sits at the centre of the layer, which is redrawn whenever the lure
// or a ripple changes. Returns NULL if it can't be loaded.
Lure *lure_create(Layer *layer);
void lure_destroy(Lure *lure);

// Dips the lure and sends out a ripple.
void lure_bob(Lure *lure);

// Ends any bob and ripples straight away.
void lure_stop(Lure *lure);

void lure_draw(Lure *lure, GContext *ctx);
