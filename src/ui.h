// Drawing helpers for the 320 x 240 screen: colours, fitted text, buttons,
// tabs, word wrap and card suits.
#pragma once

#include <M5GFX.h>
#include <stddef.h>
#include <stdint.h>

namespace ui {

using Gfx = lgfx::LovyanGFX;
using Font = lgfx::IFont;
using Datum = lgfx::textdatum_t;

constexpr int kW = 320;
constexpr int kH = 240;
constexpr int kBarH = 40;  // top bar: home button, title, optional action

// Tab strip under the bar, for screens with several pages.
constexpr int kTabTop = kBarH + 2;
constexpr int kTabH = 28;
constexpr int kBodyTop = kTabTop + kTabH + 2;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return uint16_t(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

namespace col {
constexpr uint16_t kBg = rgb(10, 12, 16);
constexpr uint16_t kBar = rgb(34, 38, 48);
constexpr uint16_t kPanel = rgb(44, 48, 60);
constexpr uint16_t kText = rgb(255, 255, 255);
constexpr uint16_t kMuted = rgb(160, 166, 178);
constexpr uint16_t kInk = rgb(0, 0, 0);
constexpr uint16_t kCard = rgb(245, 245, 240);
constexpr uint16_t kSky = rgb(200, 225, 255);
constexpr uint16_t kGreen = rgb(0, 160, 75);
constexpr uint16_t kRed = rgb(205, 35, 45);
constexpr uint16_t kYellow = rgb(250, 200, 0);
constexpr uint16_t kBlue = rgb(30, 105, 230);
constexpr uint16_t kOrange = rgb(255, 140, 0);
constexpr uint16_t kGrey = rgb(80, 84, 96);
constexpr uint16_t kGold = rgb(240, 190, 40);
constexpr uint16_t kFelt = rgb(10, 70, 40);
constexpr uint16_t kGoodText = rgb(90, 220, 130);
constexpr uint16_t kBadText = rgb(255, 110, 110);
}  // namespace col

struct Rect {
  int16_t x, y, w, h;
  bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
  int cx() const { return x + w / 2; }
  int cy() const { return y + h / 2; }
};

// Font sizes, largest first: 0 = 24 pt, 1 = 18 pt, 2 = 12 pt, 3 = 9 pt.
const Font* bold(int size);
const Font* plain(int size);

void text(Gfx& g, const char* s, int x, int y, const Font* f, uint16_t fg,
          Datum datum = lgfx::middle_center, float scale = 1.0f);

// Draws s in the largest size, starting at `largest`, that fits max_w; past
// the 9 pt size it scales the 9 pt font down.
void fit(Gfx& g, const char* s, int x, int y, int max_w, int largest, bool is_bold, uint16_t fg,
         Datum datum = lgfx::middle_center);

// 24 pt bold, scaled up to max_scale or down to fit max_w.
void big(Gfx& g, const char* s, int x, int y, int max_w, float max_scale, uint16_t fg);

void button(Gfx& g, const Rect& r, const char* label, uint16_t bg, uint16_t fg, int largest = 2);

// Word-wraps s into width w from (x, y), top-left; returns the y after it.
int wrap(Gfx& g, const char* s, int x, int y, int w, const Font* f, uint16_t fg, int line_h);

// 0 spade, 1 heart, 2 diamond, 3 club, centred on (cx, cy), about size px.
void suit(Gfx& g, int which, int cx, int cy, int size, uint16_t color);

void tabs(Gfx& g, const char* const* labels, int n, int active);
int tab_at(int x, int y, int n);  // -1 outside the strip

// "$1,000", "+$315", "-$200".
void money(char* buf, size_t n, int value, bool sign = false);

}  // namespace ui
