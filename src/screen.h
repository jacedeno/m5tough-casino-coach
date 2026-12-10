// One game screen on the home menu. The app draws the top bar (home button,
// title, optional action) and hands the rest of the screen to the game.
#pragma once

#include "ui.h"

class Screen {
 public:
  virtual ~Screen() = default;

  virtual const char* name() const = 0;           // home tile and bar title
  virtual const char* hint() const { return ""; }  // second line on the tile
  virtual uint16_t color() const = 0;             // tile colour

  virtual void enter() {}                     // opened from the home menu
  virtual void touch(int x, int y) = 0;       // a tap below the bar
  virtual void draw(ui::Gfx& g) = 0;          // everything below the bar

  // Optional button at the right of the bar (undo, reset, next page).
  virtual const char* action() const { return nullptr; }
  virtual void on_action() {}
};
