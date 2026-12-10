#include "poker.h"

namespace poker {
namespace {

// Score layout: category in bits 20..23, then up to five ranks, 4 bits each,
// most significant first.
uint32_t make(int cat, int a = 0, int b = 0, int c = 0, int d = 0, int e = 0) {
  return (uint32_t(cat) << 20) | (uint32_t(a) << 16) | (uint32_t(b) << 12) | (uint32_t(c) << 8) |
         (uint32_t(d) << 4) | uint32_t(e);
}

// Rank of the top card of the best straight in a 13-bit rank mask, or -1.
// The ace also plays low (A-2-3-4-5, top card 5).
int straight_top(uint32_t mask) {
  const uint32_t m = (mask << 1) | ((mask >> kAce) & 1);  // bit 0: ace low
  for (int top = 13; top >= 4; --top) {
    if (((m >> (top - 4)) & 0x1F) == 0x1F) return top - 1;
  }
  return -1;
}

// The k highest ranks of a mask, skipping two ranks, into out.
void highest(uint32_t mask, int skip1, int skip2, int k, int* out) {
  int n = 0;
  for (int r = kAce; r >= 0 && n < k; --r) {
    if (r == skip1 || r == skip2) continue;
    if (mask & (1u << r)) out[n++] = r;
  }
  while (n < k) out[n++] = 0;
}

struct Rng {
  uint32_t s;
  uint32_t next() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
  }
  uint32_t below(uint32_t n) { return uint32_t((uint64_t(next()) * n) >> 32); }
};

}  // namespace

uint32_t evaluate(const Card* cards, int n) {
  uint32_t suit_mask[4] = {0, 0, 0, 0};
  uint8_t count[13] = {};
  for (int i = 0; i < n; ++i) {
    suit_mask[suit_of(cards[i])] |= 1u << rank_of(cards[i]);
    ++count[rank_of(cards[i])];
  }
  const uint32_t all = suit_mask[0] | suit_mask[1] | suit_mask[2] | suit_mask[3];

  int flush = -1;
  for (int s = 0; s < 4; ++s) {
    if (__builtin_popcount(suit_mask[s]) >= 5) {
      const int top = straight_top(suit_mask[s]);
      if (top >= 0) return make(kStraightFlush, top);
      flush = s;
    }
  }

  int quad = -1, trips[2] = {-1, -1}, pairs[3] = {-1, -1, -1};
  int ntrips = 0, npairs = 0;
  for (int r = kAce; r >= 0; --r) {
    if (count[r] == 4) {
      quad = r;
    } else if (count[r] == 3) {
      if (ntrips < 2) trips[ntrips++] = r;
    } else if (count[r] == 2) {
      if (npairs < 3) pairs[npairs++] = r;
    }
  }

  int k[5];
  if (quad >= 0) {
    highest(all, quad, -1, 1, k);
    return make(kQuads, quad, k[0]);
  }
  if (ntrips >= 1 && (ntrips >= 2 || npairs >= 1)) {
    int pair = pairs[0];
    if (trips[1] > pair) pair = trips[1];
    return make(kFullHouse, trips[0], pair);
  }
  if (flush >= 0) {
    highest(suit_mask[flush], -1, -1, 5, k);
    return make(kFlush, k[0], k[1], k[2], k[3], k[4]);
  }
  const int top = straight_top(all);
  if (top >= 0) return make(kStraight, top);
  if (ntrips == 1) {
    highest(all, trips[0], -1, 2, k);
    return make(kTrips, trips[0], k[0], k[1]);
  }
  if (npairs >= 2) {
    highest(all, pairs[0], pairs[1], 1, k);
    return make(kTwoPair, pairs[0], pairs[1], k[0]);
  }
  if (npairs == 1) {
    highest(all, pairs[0], -1, 3, k);
    return make(kPair, pairs[0], k[0], k[1], k[2]);
  }
  highest(all, -1, -1, 5, k);
  return make(kHighCard, k[0], k[1], k[2], k[3], k[4]);
}

Equity equity(const Card hole[2], const Card* board, int nboard, int opponents, int trials,
              uint32_t seed) {
  if (opponents < 1) opponents = 1;
  if (opponents > 9) opponents = 9;
  if (nboard < 0) nboard = 0;
  if (nboard > 5) nboard = 5;

  uint64_t used = (1ull << hole[0]) | (1ull << hole[1]);
  for (int i = 0; i < nboard; ++i) used |= 1ull << board[i];
  Card deck[52];
  int ndeck = 0;
  for (int c = 0; c < 52; ++c) {
    if (!(used & (1ull << c))) deck[ndeck++] = Card(c);
  }

  Rng rng{seed ? seed : 0x9E3779B9u};
  const int need = (5 - nboard) + 2 * opponents;
  double share = 0;
  int wins = 0, ties = 0;
  Card hero[7], villain[7];
  for (int t = 0; t < trials; ++t) {
    // Partial Fisher-Yates: the first `need` cards of the deck are the deal.
    for (int i = 0; i < need; ++i) {
      const int j = i + int(rng.below(uint32_t(ndeck - i)));
      const Card tmp = deck[i];
      deck[i] = deck[j];
      deck[j] = tmp;
    }
    int next = 0;
    for (int i = 0; i < 5; ++i) {
      const Card c = i < nboard ? board[i] : deck[next++];
      hero[2 + i] = c;
      villain[2 + i] = c;
    }
    hero[0] = hole[0];
    hero[1] = hole[1];
    const uint32_t mine = evaluate(hero, 7);
    int tied = 0;
    bool lost = false;
    for (int o = 0; o < opponents; ++o) {
      villain[0] = deck[next++];
      villain[1] = deck[next++];
      const uint32_t theirs = evaluate(villain, 7);
      if (theirs > mine) {
        lost = true;
        break;
      }
      if (theirs == mine) ++tied;
    }
    if (lost) continue;
    if (tied == 0) {
      ++wins;
      share += 1.0;
    } else {
      ++ties;
      share += 1.0 / (tied + 1);
    }
  }
  const float n = trials > 0 ? float(trials) : 1.0f;
  return {float(share / n), wins / n, ties / n, trials};
}

Verdict verdict(float equity, int opponents) {
  if (opponents < 1) opponents = 1;
  const float fair = 1.0f / (opponents + 1);
  const float ratio = equity / fair;
  // Heads-up the bars are 60% and 50%; from 4 opponents up, 1.6x and 1.15x
  // the fair share.
  const float steps = float(opponents > 4 ? 3 : opponents - 1) / 3.0f;
  const float play = 1.2f + 0.4f * steps;
  const float careful = 1.0f + 0.15f * steps;
  if (ratio >= play) return Verdict::Play;
  if (ratio >= careful) return Verdict::Careful;
  return Verdict::Fold;
}

}  // namespace poker
