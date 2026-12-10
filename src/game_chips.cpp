// Chips: the play-money stack, net result and raffle tickets, kept in NVS so
// a power cut does not lose it.
#include <Preferences.h>
#include <odds.h>
#include <stdio.h>

#include "games.h"

using namespace ui;

namespace {

int g_stack = -1;  // -1 until loaded from NVS

void save() {
  Preferences prefs;
  if (prefs.begin("casino", false)) {
    prefs.putInt("stack", g_stack);
    prefs.end();
  }
}

const int kSteps[3] = {25, 100, 500};

Rect step_rect(int i, bool plus) {
  return Rect{int16_t(6 + i * 104), int16_t(plus ? 130 : 186), 100, 50};
}

class Chips : public Screen {
 public:
  const char* name() const override { return "CHIPS"; }
  const char* hint() const override { return "Stack and tickets"; }
  uint16_t color() const override { return rgb(160, 110, 0); }

  void enter() override { confirm_ = false; }

  const char* action() const override { return confirm_ ? "CONFIRM" : "RESET"; }
  void on_action() override {
    if (confirm_) {
      g_stack = kStartStack;
      save();
      confirm_ = false;
    } else {
      confirm_ = true;
    }
  }

  void touch(int x, int y) override {
    confirm_ = false;
    for (int i = 0; i < 3; ++i) {
      for (int plus = 0; plus < 2; ++plus) {
        if (step_rect(i, plus).contains(x, y)) {
          g_stack += plus ? kSteps[i] : -kSteps[i];
          if (g_stack < 0) g_stack = 0;
          save();
          return;
        }
      }
    }
  }

  void draw(Gfx& g) override {
    char buf[32], line[48];
    money(buf, sizeof buf, chips_stack());
    big(g, buf, kW / 2, 76, 300, 1.4f, col::kGold);

    const int net = chips_stack() - kStartStack;
    money(buf, sizeof buf, net, true);
    snprintf(line, sizeof line, "Net: %s", buf);
    const uint16_t net_color = net > 0 ? col::kGoodText : (net < 0 ? col::kBadText : col::kText);
    text(g, line, 8, 113, bold(2), net_color, lgfx::middle_left);
    snprintf(line, sizeof line, "Tickets: %d", odds::tickets(chips_stack(), kStartStack));
    text(g, line, kW - 8, 113, bold(2), col::kText, lgfx::middle_right);

    for (int i = 0; i < 3; ++i) {
      snprintf(buf, sizeof buf, "+%d", kSteps[i]);
      button(g, step_rect(i, true), buf, col::kGreen, col::kText, 1);
      snprintf(buf, sizeof buf, "-%d", kSteps[i]);
      button(g, step_rect(i, false), buf, col::kRed, col::kText, 1);
    }
    if (confirm_) {
      g.fillRect(0, kBarH, kW, 18, col::kRed);
      money(buf, sizeof buf, kStartStack);
      snprintf(line, sizeof line, "Tap CONFIRM to go back to %s", buf);
      text(g, line, kW / 2, kBarH + 9, plain(3), col::kText);
    }
  }

 private:
  bool confirm_ = false;
};

}  // namespace

int chips_stack() {
  if (g_stack < 0) {
    Preferences prefs;
    g_stack = kStartStack;
    if (prefs.begin("casino", true)) {
      g_stack = prefs.getInt("stack", kStartStack);
      prefs.end();
    }
  }
  return g_stack;
}

Screen& chips_game() {
  static Chips screen;
  return screen;
}
