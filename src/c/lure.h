#pragma once

#include <pebble.h>
#include "art.h"
#include "pond.h"

// The lure in the middle of the screen, and the ripples it makes.
typedef struct Lure Lure;

// The lure sits at the centre of the layer, which is redrawn whenever the lure
// or a ripple changes. Ripples affect the fish in the pond, which must outlive
// the lure and can be NULL. Returns NULL if the lure can't be loaded.
Lure *lure_create(Layer *layer, Pond *pond);
void lure_destroy(Lure *lure);

// Dips the lure and sends out a ripple.
void lure_bob(Lure *lure);

// Ends any bob and ripples straight away.
void lure_stop(Lure *lure);

// A hidden lure isn't drawn, but its ripples are.
void lure_set_hidden(Lure *lure, bool hidden);

// The space the lure fills when it isn't bobbing.
ArtBox lure_box(const Lure *lure);

void lure_draw(Lure *lure, GContext *ctx);
