// Roulette, craps and poker-outs arithmetic, and a casino night's ticket and
// bold-play rules. Pure C++, so the native tests run it.
#pragma once

namespace odds {

// Roulette: a bet covering `numbers` pockets that pays `payout` to 1, on an
// American (0 and 00, 38 pockets) or European (0, 37 pockets) wheel.
double roulette_p(int numbers, bool american);
double roulette_edge(int numbers, int payout, bool american);

// Craps: ways to roll `sum` with two dice, out of 36.
int dice_ways(int sum);
// Chance that a Pass Line bet wins: 244/495.
constexpr double kPassWin = 244.0 / 495.0;

// Poker outs after the flop (47 unseen cards): the rule of 2 and 4, and the
// exact chances for the turn, the river (from the turn, 46 unseen) and both.
int rule_one_card(int outs);  // outs * 2, in percent
int rule_two_cards(int outs);  // outs * 4, in percent
double exact_turn(int outs);
double exact_river(int outs);
double exact_turn_or_river(int outs);

// A common casino-night rule: 1 raffle ticket per $100 won over the starting
// stack. Change it to match your event.
int tickets(int stack, int start);

// Bold play: the bet that wins at least `need` at `payout` to 1, rounded up
// to a multiple of `chip`.
int bold_bet(int need, int payout, int chip);

}  // namespace odds
