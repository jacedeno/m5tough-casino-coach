#include "odds.h"

namespace odds {

double roulette_p(int numbers, bool american) { return numbers / (american ? 38.0 : 37.0); }

double roulette_edge(int numbers, int payout, bool american) {
  return 1.0 - roulette_p(numbers, american) * (payout + 1);
}

int dice_ways(int sum) {
  if (sum < 2 || sum > 12) return 0;
  return 6 - (sum > 7 ? sum - 7 : 7 - sum);
}

int rule_one_card(int outs) { return outs * 2; }
int rule_two_cards(int outs) { return outs * 4; }

double exact_turn(int outs) { return outs / 47.0; }
double exact_river(int outs) { return outs / 46.0; }

double exact_turn_or_river(int outs) {
  const double miss = (47.0 - outs) * (46.0 - outs) / (47.0 * 46.0);
  return 1.0 - miss;
}

int tickets(int stack, int start) {
  const int won = stack - start;
  return won > 0 ? won / 100 : 0;
}

int bold_bet(int need, int payout, int chip) {
  if (need <= 0 || payout <= 0) return 0;
  int bet = (need + payout - 1) / payout;
  if (chip > 1) bet = ((bet + chip - 1) / chip) * chip;
  return bet;
}

}  // namespace odds
