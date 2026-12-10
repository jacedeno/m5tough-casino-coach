// The games on the home menu, and the state that screens share.
#pragma once

#include <stddef.h>

#include "screen.h"

size_t game_count();
Screen* game(size_t i);

// The starting stack, in play money. Set it to what your casino night hands
// out; the CHIPS screen also lets you correct it on the device.
constexpr int kStartStack = 1000;

// The chip count, kept in NVS (game_chips.cpp).
int chips_stack();
