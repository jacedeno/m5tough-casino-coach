// Blackjack: three taps (your two cards, the dealer's upcard) and the basic
// strategy move fills the screen. "+ CARD" adds a card to the same hand;
// splits are played one hand after the other.
#include <blackjack.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "games.h"

using namespace ui;

namespace {

enum class Pick : uint8_t { First, Second, Dealer, Hit, DoubleCard, SplitCard, None };

struct State {
  bj::Hand hand;
  uint8_t dealer = 0;  // 0 until picked
  Pick pick = Pick::First;
  uint8_t pending = 0;     // split hands still to play after this one
  uint8_t split_rank = 0;  // rank of the pair that was split
  uint8_t hand_no = 1;     // which split hand is being played
};

enum class Btn : uint8_t { HitCard, PlaySplit, NextHand, NewHand };

// Appends printf-style text to buf (size n), tracking the length in len.
void append(char* buf, size_t n, size_t& len, const char* fmt, ...) {
  if (len >= n) return;
  va_list args;
  va_start(args, fmt);
  const int w = vsnprintf(buf + len, n - len, fmt, args);
  va_end(args);
  if (w > 0) len += size_t(w);
}

const char* rank_label(int r) {
  static const char* const kLabels[] = {"?", "A", "2", "3", "4", "5", "6", "7", "8", "9", "10"};
  return (r >= 0 && r <= 10) ? kLabels[r] : "?";
}

// The keypad, reused for every card: A, 2..5 on top, 6..10 below.
Rect card_rect(int i) {
  return Rect{int16_t(4 + (i % 5) * 63), int16_t(92 + (i / 5) * 75), 59, 71};
}
int card_rank(int i) { return i == 0 ? bj::kAce : i + 1; }

Rect button_rect(int i, int n) {
  const int w = (kW - 8 - (n - 1) * 6) / n;
  return Rect{int16_t(4 + i * (w + 6)), 186, int16_t(w), 50};
}

struct Look {
  const char* es;
  const char* en;
  uint16_t bg;
  uint16_t fg;
};

Look look(const bj::Advice& a, const bj::Hand& h) {
  switch (a.action) {
    case bj::Action::Hit: return {"HIT", "TAP THE TABLE", col::kGreen, col::kText};
    case bj::Action::Stand: return {"STAND", "WAVE HAND OVER CARDS", col::kRed, col::kText};
    case bj::Action::Double: return {"DOUBLE", "MATCH YOUR BET: 1 CARD", col::kYellow, col::kInk};
    case bj::Action::Split: return {"SPLIT", "MATCH YOUR BET: 2 HANDS", col::kBlue, col::kText};
    case bj::Action::Blackjack: return {"BLACKJACK!", "PAYS 3 TO 2", col::kOrange, col::kInk};
    case bj::Action::Bust: return {"BUST", "OVER 21", col::kGrey, col::kText};
    case bj::Action::Done:
      return {"", h.doubled ? "DOUBLED" : "SPLIT ACES", rgb(60, 70, 110), col::kText};
  }
  return {"", "", col::kGrey, col::kText};
}

const char* verb(bj::Action a) {
  switch (a) {
    case bj::Action::Hit: return "hit";
    case bj::Action::Stand: return "stand";
    case bj::Action::Double: return "double";
    case bj::Action::Split: return "split";
    default: return "";
  }
}

class Blackjack : public Screen {
 public:
  const char* name() const override { return "BLACKJACK"; }
  const char* hint() const override { return "Hit, stand, double"; }
  uint16_t color() const override { return rgb(20, 120, 60); }

  void enter() override {
    s_ = State{};
    depth_ = 0;
  }

  const char* action() const override { return depth_ > 0 ? "UNDO" : nullptr; }
  void on_action() override {
    if (depth_ > 0) s_ = history_[--depth_];
  }

  void touch(int x, int y) override {
    if (s_.pick != Pick::None) {
      for (int i = 0; i < 10; ++i) {
        if (card_rect(i).contains(x, y)) {
          pick(card_rank(i));
          return;
        }
      }
      return;
    }
    Btn b[3];
    const int n = buttons(b);
    for (int i = 0; i < n; ++i) {
      if (button_rect(i, n).contains(x, y)) {
        press(b[i]);
        return;
      }
    }
  }

  void draw(Gfx& g) override {
    if (s_.pick == Pick::None) {
      draw_verdict(g);
    } else {
      draw_pick(g);
    }
  }

 private:
  static constexpr int kDepth = 24;

  void push() {
    if (depth_ == kDepth) {
      memmove(history_, history_ + 1, sizeof(State) * (kDepth - 1));
      --depth_;
    }
    history_[depth_++] = s_;
  }

  void pick(int rank) {
    push();
    switch (s_.pick) {
      case Pick::First:
        s_.hand.add(rank);
        s_.pick = Pick::Second;
        break;
      case Pick::Second:
        s_.hand.add(rank);
        s_.pick = s_.dealer ? Pick::None : Pick::Dealer;
        break;
      case Pick::Dealer:
        s_.dealer = uint8_t(rank);
        s_.pick = Pick::None;
        break;
      case Pick::Hit:
        s_.hand.add(rank);
        s_.pick = Pick::None;
        break;
      case Pick::DoubleCard:
        s_.hand.add(rank);
        s_.hand.doubled = true;
        s_.pick = Pick::None;
        break;
      case Pick::SplitCard: {
        bj::Hand h;
        h.add(s_.split_rank);
        h.add(rank);
        h.from_split = true;
        h.split_aces = s_.split_rank == bj::kAce;
        s_.hand = h;
        s_.pick = Pick::None;
        break;
      }
      case Pick::None:
        break;
    }
  }

  // The buttons under a verdict, left to right: at most two, large.
  int buttons(Btn* b) const {
    const bj::Advice a = bj::advise(s_.hand, s_.dealer);
    int n = 0;
    switch (a.action) {
      case bj::Action::Split: b[n++] = Btn::PlaySplit; break;
      case bj::Action::Hit:
      case bj::Action::Stand:
      case bj::Action::Double: b[n++] = Btn::HitCard; break;
      default: break;
    }
    b[n++] = s_.pending ? Btn::NextHand : Btn::NewHand;
    return n;
  }

  void label(Btn b, char* buf, size_t n) const {
    switch (b) {
      case Btn::HitCard: snprintf(buf, n, "+ CARD"); break;
      case Btn::PlaySplit: snprintf(buf, n, "HAND %d >", s_.hand_no); break;
      case Btn::NextHand: snprintf(buf, n, "HAND %d >", s_.hand_no + 1); break;
      case Btn::NewHand: snprintf(buf, n, "NEW HAND"); break;
    }
  }

  void press(Btn b) {
    const bj::Advice a = bj::advise(s_.hand, s_.dealer);
    push();
    switch (b) {
      case Btn::HitCard:
        // After a DOUBLE verdict, the card added is the double's only card.
        s_.pick = a.action == bj::Action::Double ? Pick::DoubleCard : Pick::Hit;
        break;
      case Btn::PlaySplit:
        s_.pending++;
        s_.split_rank = s_.hand.cards[0];
        s_.pick = Pick::SplitCard;
        break;
      case Btn::NextHand:
        s_.pending--;
        s_.hand_no++;
        s_.pick = Pick::SplitCard;
        break;
      case Btn::NewHand:
        s_ = State{};
        break;
    }
  }

  // "Hand: A 7 = soft 18    Dealer: 9"
  void hand_line(char* buf, size_t n) const {
    size_t len = 0;
#define put(...) append(buf, n, len, __VA_ARGS__)
    if (s_.pick == Pick::SplitCard) {
      put("Hand %d: %s + ?", s_.hand_no, rank_label(s_.split_rank));
    } else {
      if (s_.hand.from_split) {
        put("Hand %d:", s_.hand_no);
      } else {
        put("Hand:");
      }
      for (int i = 0; i < s_.hand.n; ++i) put(" %s", rank_label(s_.hand.cards[i]));
      if (s_.hand.n == 0) put(" -");
      if (s_.hand.n >= 2) {
        const bj::Total t = bj::total(s_.hand);
        put(" = %s%d", t.soft ? "soft " : "", t.value);
      }
    }
    put("    Dealer: %s", s_.dealer ? rank_label(s_.dealer) : "-");
    if (s_.pending) put("    %d to play", s_.pending);
#undef put
  }

  void draw_pick(Gfx& g) {
    char prompt[32] = "";
    switch (s_.pick) {
      case Pick::First: snprintf(prompt, sizeof prompt, "YOUR CARD 1"); break;
      case Pick::Second: snprintf(prompt, sizeof prompt, "YOUR CARD 2"); break;
      case Pick::Dealer: snprintf(prompt, sizeof prompt, "DEALER UP CARD"); break;
      case Pick::Hit: snprintf(prompt, sizeof prompt, "NEW CARD"); break;
      case Pick::DoubleCard: snprintf(prompt, sizeof prompt, "DOUBLE-DOWN CARD"); break;
      case Pick::SplitCard: snprintf(prompt, sizeof prompt, "HAND %d: CARD 2", s_.hand_no); break;
      case Pick::None: break;
    }
    const bool dealer = s_.pick == Pick::Dealer;
    fit(g, prompt, 8, 58, 304, 1, true, dealer ? col::kSky : col::kGold, lgfx::middle_left);
    char line[80];
    hand_line(line, sizeof line);
    fit(g, line, 8, 81, 304, 3, false, col::kText, lgfx::middle_left);
    for (int i = 0; i < 10; ++i) {
      const Rect r = card_rect(i);
      g.fillRoundRect(r.x, r.y, r.w, r.h, 8, dealer ? col::kSky : col::kCard);
      const bool ten = card_rank(i) == 10;
      text(g, rank_label(card_rank(i)), r.cx(), r.cy() - (ten ? 8 : 0), bold(1), col::kInk);
      if (ten) text(g, "J Q K", r.cx(), r.cy() + 22, plain(3), col::kInk);
    }
  }

  void draw_verdict(Gfx& g) {
    const bj::Advice a = bj::advise(s_.hand, s_.dealer);
    const Look l = look(a, s_.hand);
    g.fillRect(0, kBarH, kW, kH - kBarH, l.bg);

    char word[24];
    if (a.action == bj::Action::Done) {
      snprintf(word, sizeof word, "TOTAL %d", a.total);
    } else {
      snprintf(word, sizeof word, "%s", l.es);
    }
    big(g, word, kW / 2, 78, 300, 1.6f, l.fg);
    fit(g, l.en, kW / 2, 114, 308, 3, true, l.fg);

    char what[24];
    switch (a.kind) {
      case bj::Kind::Pair: snprintf(what, sizeof what, "pair of %s", rank_label(a.pair_rank)); break;
      case bj::Kind::Soft: snprintf(what, sizeof what, "soft %d", a.total); break;
      case bj::Kind::Hard: snprintf(what, sizeof what, "%d", a.total); break;
    }
    char reason[64];
    char note[80];
    note[0] = 0;
    const bool ace_up = s_.dealer == bj::kAce && s_.hand.n == 2 && !s_.hand.from_split;
    switch (a.action) {
      case bj::Action::Blackjack:
        snprintf(reason, sizeof reason, "A + 10: pays 3 to 2");
        if (ace_up) snprintf(note, sizeof note, "Insurance / even money: NO");
        break;
      case bj::Action::Bust:
        snprintf(reason, sizeof reason, "Total %d: you lose this hand", a.total);
        break;
      case bj::Action::Done:
        snprintf(reason, sizeof reason, "%s",
                 s_.hand.doubled ? "Doubled: one card only" : "Split aces: one card each");
        break;
      default:
        snprintf(reason, sizeof reason, "%s vs %s: %s", what, rank_label(s_.dealer),
                 verb(a.action));
        if (a.fallback) {
          snprintf(note, sizeof note, "No double with 3+ cards");
        } else if (ace_up) {
          snprintf(note, sizeof note, "Insurance: NEVER");
        }
        break;
    }
    if (!note[0]) hand_line(note, sizeof note);
    fit(g, reason, kW / 2, 140, 308, 2, true, l.fg);
    fit(g, note, kW / 2, 165, 308, 3, false, l.fg);

    Btn b[3];
    const int n = buttons(b);
    for (int i = 0; i < n; ++i) {
      char text_buf[24];
      label(b[i], text_buf, sizeof text_buf);
      button(g, button_rect(i, n), text_buf, col::kBg, col::kText, 1);
    }
  }

  State s_;
  State history_[kDepth];
  int depth_ = 0;
};

}  // namespace

Screen& blackjack_game() {
  static Blackjack screen;
  return screen;
}
