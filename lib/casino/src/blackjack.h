// Blackjack basic strategy for 4 to 8 decks: the dealer hits soft 17, double
// after split is allowed, no surrender. Pure C++, so the native tests run it.
#pragma once

#include <stdint.h>

namespace bj {

// Card ranks: 1 is the ace, then 2..10, where 10 also covers J, Q and K.
constexpr int kAce = 1;

struct Hand {
  static constexpr int kMax = 12;
  uint8_t cards[kMax] = {};
  uint8_t n = 0;
  bool from_split = false;  // this hand came from a split (21 is not blackjack)
  bool split_aces = false;  // split aces get one card each and stop
  bool doubled = false;     // doubled down: one card, then stop
  bool add(int rank);
};

struct Total {
  int value;  // best total: one ace counts 11 when that does not bust
  bool soft;  // an ace is counting 11
};
Total total(const Hand& h);

enum class Action : uint8_t { Hit, Stand, Double, Split, Blackjack, Bust, Done };
enum class Kind : uint8_t { Hard, Soft, Pair };

struct Advice {
  Action action;
  Kind kind;
  int total;
  int pair_rank;  // the pair's rank when kind is Pair
  bool fallback;  // the chart says double, but a hand of 3+ cards cannot
};

// dealer is the dealer's upcard, 1..10. The hand needs at least two cards.
Advice advise(const Hand& h, int dealer);

// Raw chart cells: 'H' hit, 'S' stand, 'P' split, 'D' double or else hit,
// 'X' double or else stand.
char chart_hard(int total, int dealer);
char chart_soft(int total, int dealer);
char chart_pair(int rank, int dealer);

}  // namespace bj
