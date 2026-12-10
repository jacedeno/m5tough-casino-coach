// Plan for a prize: when the night is a tournament (top 3 by winnings), play
// the minimum most of the night, then go big at the end. The calculator gives
// the bet per hand that reaches the target in N winning hands.
#include <odds.h>
#include <stdio.h>

#include "games.h"

using namespace ui;

namespace {

int g_target = 0;  // 0 until first opened

constexpr int kChip = 25;  // bets rounded up to the smallest chip

const char* const kTabs[] = {"CALCULATE", "TIPS"};

const Rect kTargetButtons[4] = {
    {4, 102, 48, 38}, {56, 102, 48, 38}, {216, 102, 48, 38}, {268, 102, 48, 38}};
const int kTargetSteps[4] = {-500, -100, 100, 500};
const char* const kTargetLabels[4] = {"-500", "-100", "+100", "+500"};

class Plan : public Screen {
 public:
  const char* name() const override { return "PRIZE PLAN"; }
  const char* hint() const override { return "How to reach the top 3"; }
  uint16_t color() const override { return rgb(190, 80, 20); }

  void enter() override {
    if (g_target <= 0) g_target = (2 * kStartStack + 99) / 100 * 100;  // double, up to $100
  }

  void touch(int x, int y) override {
    const int t = tab_at(x, y, 2);
    if (t >= 0) {
      tab_ = t;
      return;
    }
    if (tab_ != 0) return;
    for (int i = 0; i < 4; ++i) {
      if (kTargetButtons[i].contains(x, y)) {
        g_target += kTargetSteps[i];
        if (g_target < 100) g_target = 100;
        return;
      }
    }
  }

  void draw(Gfx& g) override {
    tabs(g, kTabs, 2, tab_);
    if (tab_ == 0) {
      draw_calculator(g);
    } else {
      draw_advice(g);
    }
  }

 private:
  void draw_calculator(Gfx& g) {
    const int stack = chips_stack();
    const int need = g_target - stack;
    char buf[32], line[64];

    money(buf, sizeof buf, stack);
    snprintf(line, sizeof line, "You have %s", buf);
    fit(g, line, 6, 87, 150, 2, true, col::kText, lgfx::middle_left);
    if (need > 0) {
      money(buf, sizeof buf, need);
      snprintf(line, sizeof line, "%s to go", buf);
      fit(g, line, kW - 6, 87, 150, 2, true, col::kGoodText, lgfx::middle_right);
    } else {
      fit(g, "Goal reached", kW - 6, 87, 150, 2, true, col::kGoodText, lgfx::middle_right);
    }

    for (int i = 0; i < 4; ++i) {
      button(g, kTargetButtons[i], kTargetLabels[i], col::kPanel, col::kText, 3);
    }
    money(buf, sizeof buf, g_target);
    text(g, "GOAL", kW / 2, 110, plain(3), col::kMuted);
    fit(g, buf, kW / 2, 129, 104, 2, true, col::kGold);

    if (need <= 0) {
      wrap(g, "You made it: drop back to the minimum bet and protect your stack.", 8, 156, 304,
           plain(2), col::kText, 24);
      return;
    }
    // Bet per hand so that N winning hands at 1:1 reach the target.
    for (int wins = 1; wins <= 4; ++wins) {
      const int y = 146 + (wins - 1) * 23;
      const int bet = odds::bold_bet(need, wins, kChip);
      const bool fits = bet <= stack;
      const bool sweet = wins == 2 || wins == 3;
      if (sweet) g.fillRoundRect(2, y, kW - 4, 21, 5, col::kPanel);
      snprintf(line, sizeof line, wins == 1 ? "Win %d hand" : "Win %d hands", wins);
      text(g, line, 8, y + 11, bold(3), fits ? col::kText : col::kMuted, lgfx::middle_left);
      if (fits) {
        money(buf, sizeof buf, bet);
        snprintf(line, sizeof line, "%s per hand", buf);
      } else {
        snprintf(line, sizeof line, "not enough");
      }
      text(g, line, kW - 8, y + 11, bold(3), fits ? col::kGold : col::kMuted,
           lgfx::middle_right);
    }
  }

  void draw_advice(Gfx& g) {
    static const char* const kSteps[] = {
        "1. Most of the night: bet the minimum and follow the coach.",
        "2. Last 20-30 min: find out what the leaders have.",
        "3. Then bet big: 2 or 3 winning hands should reach the goal.",
        "4. Take every DOUBLE and SPLIT: more variance, almost free.",
        "Prizes to the top 3? Then go bold late.",
    };
    int y = kBodyTop + 2;
    for (int i = 0; i < 5; ++i) {
      y = wrap(g, kSteps[i], 6, y, 308, i == 4 ? bold(3) : plain(3),
               i == 4 ? col::kGold : col::kText, 16);
      y += 4;
    }
  }

  int tab_ = 0;
};

}  // namespace

Screen& plan_game() {
  static Plan screen;
  return screen;
}
