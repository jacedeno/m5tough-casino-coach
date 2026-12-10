// Casino Coach on the M5Stack Tough: splash, home menu of games, top bar.
#include <M5Unified.h>

#include "games.h"
#include "ui.h"

using namespace ui;

namespace {

M5Canvas frame(&M5.Display);

enum class Mode : uint8_t { Splash, Home, Game };
Mode mode = Mode::Splash;
Screen* current = nullptr;
uint32_t splash_end = 0;
bool dirty = true;

const Rect kHomeButton{0, 0, 106, kBarH};
const Rect kActionButton{kW - 106, 0, 106, kBarH};

void draw_bar(Gfx& g, const char* title, bool home, const char* action) {
  g.fillRect(0, 0, kW, kBarH, col::kBar);
  int left = 6, right = kW - 6;
  if (home) {
    button(g, Rect{4, 4, 98, kBarH - 8}, "< HOME", col::kPanel, col::kText, 3);
    left = 106;
  }
  if (action) {
    button(g, Rect{kW - 102, 4, 98, kBarH - 8}, action, col::kGrey, col::kText, 3);
    right = kW - 106;
  }
  fit(g, title, (left + right) / 2, kBarH / 2, right - left - 4, 2, true, col::kGold);
}

void draw_splash(Gfx& g) {
  g.fillScreen(col::kFelt);
  big(g, "CASINO", kW / 2, 52, 300, 1.3f, col::kGold);
  big(g, "COACH", kW / 2, 104, 300, 1.3f, col::kText);
  const uint16_t colors[4] = {col::kText, col::kRed, col::kRed, col::kText};
  for (int i = 0; i < 4; ++i) suit(g, i, 85 + i * 50, 152, 30, colors[i]);
  text(g, "by Jose Cedeno", kW / 2, 204, plain(2), col::kText);
}

Rect tile(size_t i, size_t n) {
  const int cols = n <= 3 ? 1 : 2;
  const int rows = int((n + cols - 1) / cols);
  const int top = kBarH + 6, bottom = kH - 20, gap = 6;
  const int w = (kW - 12 - (cols - 1) * gap) / cols;
  int h = (bottom - top - (rows - 1) * gap) / rows;
  if (h > 90) h = 90;
  const int c = int(i) % cols, r = int(i) / cols;
  return Rect{int16_t(6 + c * (w + gap)), int16_t(top + r * (h + gap)), int16_t(w), int16_t(h)};
}

void draw_home(Gfx& g) {
  g.fillScreen(col::kBg);
  draw_bar(g, "CASINO COACH", false, nullptr);
  const size_t n = game_count();
  for (size_t i = 0; i < n; ++i) {
    const Rect r = tile(i, n);
    Screen* s = game(i);
    g.fillRoundRect(r.x, r.y, r.w, r.h, 10, s->color());
    fit(g, s->name(), r.cx(), r.cy() - 9, r.w - 12, 2, true, col::kText);
    fit(g, s->hint(), r.cx(), r.cy() + 13, r.w - 12, 3, false, col::kText);
  }
  text(g, "by Jose Cedeno", kW / 2, kH - 9, plain(3), col::kMuted);
}

void render() {
  switch (mode) {
    case Mode::Splash:
      draw_splash(frame);
      break;
    case Mode::Home:
      draw_home(frame);
      break;
    case Mode::Game:
      frame.fillScreen(col::kBg);
      current->draw(frame);
      draw_bar(frame, current->name(), true, current->action());
      break;
  }
}

// After the splash the app opens the first game (blackjack); the home menu
// is one tap away.
void open_first_game() {
  current = game(0);
  current->enter();
  mode = Mode::Game;
}

void on_touch(int x, int y) {
  switch (mode) {
    case Mode::Splash:
      open_first_game();
      break;
    case Mode::Home: {
      const size_t n = game_count();
      for (size_t i = 0; i < n; ++i) {
        if (tile(i, n).contains(x, y)) {
          current = game(i);
          current->enter();
          mode = Mode::Game;
          break;
        }
      }
      break;
    }
    case Mode::Game:
      if (kHomeButton.contains(x, y)) {
        mode = Mode::Home;
      } else if (current->action() && kActionButton.contains(x, y)) {
        current->on_action();
      } else if (y >= kBarH) {
        current->touch(x, y);
      }
      break;
  }
}

}  // namespace

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setBrightness(170);
  frame.setColorDepth(16);
  frame.setPsram(true);
  frame.createSprite(kW, kH);
  chips_stack();  // load the stack from NVS once, at boot
  splash_end = millis() + 1500;
}

void loop() {
  M5.update();
  if (mode == Mode::Splash && millis() >= splash_end) {
    open_first_game();
    dirty = true;
  }
  const auto& t = M5.Touch.getDetail();
  if (t.wasPressed()) {
    on_touch(t.x, t.y);
    dirty = true;
  }
  if (dirty) {
    render();
    frame.pushSprite(0, 0);
    dirty = false;
  }
  delay(10);
}
