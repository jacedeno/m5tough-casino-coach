// Texas Hold'em: a 7-card evaluator and a Monte Carlo equity estimate.
// Pure C++, so the native tests run it.
#pragma once

#include <stdint.h>

namespace poker {

// A card is rank * 4 + suit: rank 0..12 is 2..A, suit 0..3.
using Card = uint8_t;
constexpr Card card(int rank, int suit) { return Card(rank * 4 + suit); }
constexpr int rank_of(Card c) { return c >> 2; }
constexpr int suit_of(Card c) { return c & 3; }
constexpr int kAce = 12;

enum Category : uint8_t {
  kHighCard,
  kPair,
  kTwoPair,
  kTrips,
  kStraight,
  kFlush,
  kFullHouse,
  kQuads,
  kStraightFlush,
};

// The best 5-card hand among n (5..7) cards. A higher score is a better hand;
// equal scores split the pot.
uint32_t evaluate(const Card* cards, int n);
inline Category category(uint32_t score) { return Category(score >> 20); }

struct Equity {
  float equity;  // wins plus shares of split pots, 0..1
  float win;     // outright wins, 0..1
  float tie;     // pots split, 0..1
  int trials;
};

// Equity of `hole` against `opponents` (1..9) random hands, with nboard
// (0..5) known board cards, over `trials` random deals.
Equity equity(const Card hole[2], const Card* board, int nboard, int opponents, int trials,
              uint32_t seed);

enum class Verdict : uint8_t { Play, Careful, Fold };

// A beginner's rule against random hands: compares the equity with the fair
// share 1 / (opponents + 1), with a lower bar heads-up, where shares bunch up.
Verdict verdict(float equity, int opponents);

}  // namespace poker
