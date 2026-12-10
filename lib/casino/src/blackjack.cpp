#include "blackjack.h"

namespace bj {
namespace {

// Columns: the dealer's upcard 2, 3, 4, 5, 6, 7, 8, 9, 10, A.
int column(int dealer) { return dealer == kAce ? 9 : dealer - 2; }

// Hard totals 4..21.
const char* const kHard[] = {
    "HHHHHHHHHH",  //  4
    "HHHHHHHHHH",  //  5
    "HHHHHHHHHH",  //  6
    "HHHHHHHHHH",  //  7
    "HHHHHHHHHH",  //  8
    "HDDDDHHHHH",  //  9
    "DDDDDDDDHH",  // 10
    "DDDDDDDDDD",  // 11: doubles against the ace too when the dealer hits soft 17
    "HHSSSHHHHH",  // 12
    "SSSSSHHHHH",  // 13
    "SSSSSHHHHH",  // 14
    "SSSSSHHHHH",  // 15: would surrender against 10 and A; no surrender here
    "SSSSSHHHHH",  // 16: would surrender against 9, 10 and A
    "SSSSSSSSSS",  // 17
    "SSSSSSSSSS",  // 18
    "SSSSSSSSSS",  // 19
    "SSSSSSSSSS",  // 20
    "SSSSSSSSSS",  // 21
};

// Soft totals 12..21 (A,A that cannot split is soft 12).
const char* const kSoft[] = {
    "HHHHHHHHHH",  // 12
    "HHHDDHHHHH",  // 13 A,2
    "HHHDDHHHHH",  // 14 A,3
    "HHDDDHHHHH",  // 15 A,4
    "HHDDDHHHHH",  // 16 A,5
    "HDDDDHHHHH",  // 17 A,6
    "XXXXXSSHHH",  // 18 A,7: doubles against 2 when the dealer hits soft 17
    "SSSSXSSSSS",  // 19 A,8: doubles against 6 when the dealer hits soft 17
    "SSSSSSSSSS",  // 20 A,9
    "SSSSSSSSSS",  // 21
};

// Pairs by rank: A, 2..10. Double after split allowed.
const char* const kPair[] = {
    "PPPPPPPPPP",  // A,A
    "PPPPPPHHHH",  // 2,2
    "PPPPPPHHHH",  // 3,3
    "HHHPPHHHHH",  // 4,4
    "DDDDDDDDHH",  // 5,5: played as hard 10
    "PPPPPHHHHH",  // 6,6
    "PPPPPPHHHH",  // 7,7
    "PPPPPPPPPP",  // 8,8
    "PPPPPSPPSS",  // 9,9
    "SSSSSSSSSS",  // 10,10
};

int clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

}  // namespace

bool Hand::add(int rank) {
  if (n >= kMax || rank < 1 || rank > 10) return false;
  cards[n++] = uint8_t(rank);
  return true;
}

Total total(const Hand& h) {
  int sum = 0;
  bool ace = false;
  for (int i = 0; i < h.n; ++i) {
    sum += h.cards[i];
    if (h.cards[i] == kAce) ace = true;
  }
  if (ace && sum + 10 <= 21) return {sum + 10, true};
  return {sum, false};
}

char chart_hard(int total, int dealer) { return kHard[clamp(total, 4, 21) - 4][column(dealer)]; }
char chart_soft(int total, int dealer) { return kSoft[clamp(total, 12, 21) - 12][column(dealer)]; }
char chart_pair(int rank, int dealer) { return kPair[clamp(rank, 1, 10) - 1][column(dealer)]; }

Advice advise(const Hand& h, int dealer) {
  const Total t = total(h);
  Advice a{Action::Stand, t.soft ? Kind::Soft : Kind::Hard, t.value, 0, false};
  if (t.value > 21) {
    a.action = Action::Bust;
    return a;
  }
  if (h.n == 2 && t.value == 21 && !h.from_split) {
    a.action = Action::Blackjack;
    return a;
  }
  if (h.doubled || (h.split_aces && h.n >= 2)) {
    a.action = Action::Done;
    return a;
  }
  const bool two = h.n == 2;
  char cell;
  if (two && h.cards[0] == h.cards[1]) {
    a.kind = Kind::Pair;
    a.pair_rank = h.cards[0];
    cell = chart_pair(h.cards[0], dealer);
  } else if (t.soft) {
    cell = chart_soft(t.value, dealer);
  } else {
    cell = chart_hard(t.value, dealer);
  }
  switch (cell) {
    case 'H': a.action = Action::Hit; break;
    case 'P': a.action = Action::Split; break;
    case 'D':
      a.action = two ? Action::Double : Action::Hit;
      a.fallback = !two;
      break;
    case 'X':
      a.action = two ? Action::Double : Action::Stand;
      a.fallback = !two;
      break;
    default: a.action = Action::Stand; break;
  }
  return a;
}

}  // namespace bj
