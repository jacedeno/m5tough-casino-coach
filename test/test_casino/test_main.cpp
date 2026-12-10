// Native tests for the casino module: the blackjack chart against the
// published 4-8 deck, dealer-hits-soft-17, DAS, no-surrender basic strategy;
// the poker evaluator and equity; the odds arithmetic.
#include <blackjack.h>
#include <odds.h>
#include <poker.h>
#include <stdio.h>
#include <string.h>
#include <unity.h>

#include <initializer_list>

void setUp() {}
void tearDown() {}

// ---------------------------------------------------------------- blackjack

namespace {

bj::Hand hand(std::initializer_list<int> cards) {
  bj::Hand h;
  for (int c : cards) h.add(c);
  return h;
}

char code(bj::Action a) {
  switch (a) {
    case bj::Action::Hit: return 'H';
    case bj::Action::Stand: return 'S';
    case bj::Action::Double: return 'D';
    case bj::Action::Split: return 'P';
    case bj::Action::Blackjack: return 'B';
    case bj::Action::Bust: return 'X';
    case bj::Action::Done: return '-';
  }
  return '?';
}

void expect(char want, int dealer, std::initializer_list<int> cards, int line) {
  char msg[32];
  snprintf(msg, sizeof msg, "case on line %d", line);
  const char got = code(bj::advise(hand(cards), dealer).action);
  TEST_ASSERT_EQUAL_INT_MESSAGE(want, got, msg);
}

#define EXPECT(want, dealer, ...) expect(want, dealer, {__VA_ARGS__}, __LINE__)
constexpr int A = bj::kAce;

}  // namespace

void test_totals() {
  bj::Total t = bj::total(hand({A, 6}));
  TEST_ASSERT_EQUAL_INT(17, t.value);
  TEST_ASSERT_TRUE(t.soft);
  t = bj::total(hand({A, 6, 10}));
  TEST_ASSERT_EQUAL_INT(17, t.value);
  TEST_ASSERT_FALSE(t.soft);
  t = bj::total(hand({A, A, 9}));
  TEST_ASSERT_EQUAL_INT(21, t.value);
  TEST_ASSERT_TRUE(t.soft);
  t = bj::total(hand({10, 6, 8}));
  TEST_ASSERT_EQUAL_INT(24, t.value);
}

void test_hard() {
  EXPECT('H', 2, 5, 3);    // 8
  EXPECT('H', 2, 5, 4);    // 9 vs 2
  EXPECT('D', 3, 5, 4);    // 9 vs 3
  EXPECT('H', 7, 5, 4);    // 9 vs 7
  EXPECT('D', 9, 6, 4);    // 10 vs 9
  EXPECT('H', 10, 6, 4);   // 10 vs 10
  EXPECT('H', A, 6, 4);    // 10 vs A
  EXPECT('D', A, 6, 5);    // 11 vs A (H17)
  EXPECT('D', 10, 7, 4);   // 11 vs 10
  EXPECT('H', 2, 10, 2);   // 12 vs 2
  EXPECT('H', 3, 10, 2);   // 12 vs 3
  EXPECT('S', 4, 10, 2);   // 12 vs 4
  EXPECT('H', 7, 10, 2);   // 12 vs 7
  EXPECT('S', 2, 10, 3);   // 13 vs 2
  EXPECT('S', 6, 10, 6);   // 16 vs 6
  EXPECT('H', 7, 10, 6);   // 16 vs 7
  EXPECT('H', 10, 10, 6);  // 16 vs 10, no surrender
  EXPECT('H', A, 10, 5);   // 15 vs A, no surrender
  EXPECT('S', A, 10, 7);   // 17 vs A, no surrender
  EXPECT('S', 10, 10, 9);  // 19
}

void test_soft() {
  EXPECT('H', 4, A, 2);  // A,2 vs 4
  EXPECT('D', 5, A, 2);  // A,2 vs 5
  EXPECT('D', 4, A, 4);  // A,4 vs 4
  EXPECT('H', 3, A, 5);  // A,5 vs 3
  EXPECT('H', 2, A, 6);  // A,6 vs 2
  EXPECT('D', 3, A, 6);  // A,6 vs 3
  EXPECT('D', 2, A, 7);  // A,7 vs 2 (H17)
  EXPECT('D', 6, A, 7);  // A,7 vs 6
  EXPECT('S', 7, A, 7);  // A,7 vs 7
  EXPECT('S', 8, A, 7);  // A,7 vs 8
  EXPECT('H', 9, A, 7);  // A,7 vs 9
  EXPECT('H', A, A, 7);  // A,7 vs A
  EXPECT('D', 6, A, 8);  // A,8 vs 6 (H17)
  EXPECT('S', 5, A, 8);  // A,8 vs 5
  EXPECT('S', 6, A, 9);  // A,9 vs 6
}

void test_pairs() {
  EXPECT('P', A, A, A);
  EXPECT('P', A, 8, 8);    // no surrender: split 8s against the ace
  EXPECT('P', 10, 8, 8);
  EXPECT('S', 7, 9, 9);
  EXPECT('P', 8, 9, 9);
  EXPECT('S', 10, 9, 9);
  EXPECT('S', A, 9, 9);
  EXPECT('S', 6, 10, 10);
  EXPECT('D', 9, 5, 5);
  EXPECT('H', 10, 5, 5);
  EXPECT('P', 5, 4, 4);    // DAS
  EXPECT('H', 4, 4, 4);
  EXPECT('P', 2, 6, 6);    // DAS
  EXPECT('H', 7, 6, 6);
  EXPECT('P', 7, 7, 7);
  EXPECT('H', 8, 7, 7);
  EXPECT('P', 2, 2, 2);    // DAS
  EXPECT('P', 7, 2, 2);
  EXPECT('H', 8, 2, 2);
  EXPECT('P', 3, 3, 3);
}

void test_three_cards() {
  EXPECT('H', 6, 5, 4, 2);   // 11: double is gone, hit
  EXPECT('S', 3, A, 3, 4);   // soft 18 vs 3: double is gone, stand
  EXPECT('H', 9, A, 2, 5);   // soft 18 vs 9
  EXPECT('H', 10, 7, 5, 4);  // 16 vs 10
  EXPECT('S', 5, 2, 2, 8);   // 12 vs 5, not a pair any more
  EXPECT('X', 10, 10, 6, 8); // bust
  const bj::Advice a = bj::advise(hand({5, 4, 2}), 6);
  TEST_ASSERT_TRUE(a.fallback);
}

void test_blackjack_and_splits() {
  EXPECT('B', 10, A, 10);
  bj::Hand h = hand({A, 10});
  h.from_split = true;
  TEST_ASSERT_EQUAL_INT('S', code(bj::advise(h, 10).action));
  h = hand({A, 6});
  h.from_split = true;
  h.split_aces = true;
  TEST_ASSERT_EQUAL_INT('-', code(bj::advise(h, 10).action));
  h = hand({5, 6, 4});
  h.doubled = true;
  TEST_ASSERT_EQUAL_INT('-', code(bj::advise(h, 10).action));
  h = hand({8, 8});
  h.from_split = true;  // resplit
  TEST_ASSERT_EQUAL_INT('P', code(bj::advise(h, 6).action));
}

// -------------------------------------------------------------------- poker

namespace {

int parse(const char* s, poker::Card* out) {
  static const char kRanks[] = "23456789TJQKA";
  static const char kSuits[] = "cdhs";
  int n = 0;
  for (; s[0] && s[1]; s += 2) {
    const int r = int(strchr(kRanks, s[0]) - kRanks);
    const int u = int(strchr(kSuits, s[1]) - kSuits);
    out[n++] = poker::card(r, u);
  }
  return n;
}

uint32_t ev(const char* s) {
  poker::Card c[7];
  const int n = parse(s, c);
  return poker::evaluate(c, n);
}

float eq(const char* hole, int opponents, int trials) {
  poker::Card h[2];
  parse(hole, h);
  return poker::equity(h, nullptr, 0, opponents, trials, 12345).equity;
}

}  // namespace

void test_categories() {
  TEST_ASSERT_EQUAL_INT(poker::kStraightFlush, poker::category(ev("AsKsQsJsTs")));
  TEST_ASSERT_EQUAL_INT(poker::kStraightFlush, poker::category(ev("As2s3s4s5s")));
  TEST_ASSERT_EQUAL_INT(poker::kQuads, poker::category(ev("AsAdAhAc2d")));
  TEST_ASSERT_EQUAL_INT(poker::kFullHouse, poker::category(ev("KsKdKh2c2d")));
  TEST_ASSERT_EQUAL_INT(poker::kFlush, poker::category(ev("AsKsQsJs9s")));
  TEST_ASSERT_EQUAL_INT(poker::kStraight, poker::category(ev("As2d3h4c5d")));
  TEST_ASSERT_EQUAL_INT(poker::kTrips, poker::category(ev("AsAdAh2c3d")));
  TEST_ASSERT_EQUAL_INT(poker::kTwoPair, poker::category(ev("AsAd2h2c3d")));
  TEST_ASSERT_EQUAL_INT(poker::kPair, poker::category(ev("AsAd2h4c3d")));
  TEST_ASSERT_EQUAL_INT(poker::kHighCard, poker::category(ev("As3d5h7c9d")));
}

void test_comparisons() {
  // Royal beats a king-high straight flush; a wheel is the lowest straight.
  TEST_ASSERT_TRUE(ev("AsKsQsJsTs2d3c") > ev("KsQsJsTs9s2d3c"));
  TEST_ASSERT_TRUE(ev("2s3d4h5c6d") > ev("As2d3h4c5d"));
  TEST_ASSERT_TRUE(ev("2s3s4s5s6s") > ev("As2s3s4s5s"));
  // A flush on the board with a straight: the flush plays.
  TEST_ASSERT_EQUAL_INT(poker::kFlush, poker::category(ev("2s5s9sJsKsTdQh")));
  // Three pairs: the top two pairs and the best kicker, which may be the third pair.
  TEST_ASSERT_EQUAL_INT(poker::kTwoPair, poker::category(ev("AsAdKhKc2d2c7h")));
  TEST_ASSERT_TRUE(ev("AsAdKhKc2d2c8h") > ev("AsAdKhKc2d2c7h"));
  TEST_ASSERT_TRUE(ev("AsAdKhKcQd2c2h") > ev("AsAdKhKc2d2c8h"));
  // Two sets: aces full of kings beat aces full of queens.
  TEST_ASSERT_TRUE(ev("AsAdAhKcKdKh2c") > ev("AsAdAhQcQdQh2c"));
  // Kicker: AK beats AQ on A-7-5-3-2.
  TEST_ASSERT_TRUE(ev("AsKdAh7c5d3s2h") > ev("AdQcAh7c5d3s2h"));
  // The board plays: a tie.
  TEST_ASSERT_EQUAL_UINT32(ev("AsKsQsJsTs2d3c"), ev("AsKsQsJsTs4h5h"));
  // Quads with the best kicker from the board.
  TEST_ASSERT_TRUE(ev("9s9d9h9cAd2c3c") > ev("9s9d9h9cKd2c3c"));
}

void test_equity() {
  const float aa = eq("AsAh", 1, 20000);
  TEST_ASSERT_FLOAT_WITHIN(0.015f, 0.852f, aa);
  const float ako = eq("AsKd", 1, 20000);
  TEST_ASSERT_FLOAT_WITHIN(0.015f, 0.653f, ako);
  const float seven_two = eq("7s2d", 1, 20000);
  TEST_ASSERT_FLOAT_WITHIN(0.015f, 0.346f, seven_two);
  const float aa3 = eq("AsAh", 3, 20000);
  TEST_ASSERT_FLOAT_WITHIN(0.015f, 0.639f, aa3);
  // With a known board: AA against one hand on K-7-2 rainbow is ~86%; with
  // the full board dealt there is nothing left to draw.
  poker::Card h[2], b[5];
  parse("AsAh", h);
  parse("Kd7c2h", b);
  TEST_ASSERT_FLOAT_WITHIN(0.03f, 0.88f, poker::equity(h, b, 3, 1, 20000, 7).equity);
}

void test_verdict() {
  TEST_ASSERT_EQUAL_INT(int(poker::Verdict::Play), int(poker::verdict(0.85f, 1)));
  TEST_ASSERT_EQUAL_INT(int(poker::Verdict::Play), int(poker::verdict(0.65f, 1)));
  TEST_ASSERT_EQUAL_INT(int(poker::Verdict::Careful), int(poker::verdict(0.54f, 1)));
  TEST_ASSERT_EQUAL_INT(int(poker::Verdict::Fold), int(poker::verdict(0.35f, 1)));
  TEST_ASSERT_EQUAL_INT(int(poker::Verdict::Play), int(poker::verdict(0.21f, 8)));
  TEST_ASSERT_EQUAL_INT(int(poker::Verdict::Fold), int(poker::verdict(0.08f, 8)));
}

// --------------------------------------------------------------------- odds

void test_roulette() {
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 0.0526, odds::roulette_edge(1, 35, true));
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 0.0526, odds::roulette_edge(18, 1, true));
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 0.0789, odds::roulette_edge(5, 6, true));
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 0.0270, odds::roulette_edge(12, 2, false));
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 0.3158, odds::roulette_p(12, true));
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 0.0263, odds::roulette_p(1, true));
}

void test_dice_and_outs() {
  int sum = 0;
  for (int s = 2; s <= 12; ++s) sum += odds::dice_ways(s);
  TEST_ASSERT_EQUAL_INT(36, sum);
  TEST_ASSERT_EQUAL_INT(6, odds::dice_ways(7));
  TEST_ASSERT_EQUAL_INT(1, odds::dice_ways(12));
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 0.4929, odds::kPassWin);
  TEST_ASSERT_EQUAL_INT(18, odds::rule_one_card(9));
  TEST_ASSERT_EQUAL_INT(36, odds::rule_two_cards(9));
  TEST_ASSERT_FLOAT_WITHIN(1e-3, 0.1915, odds::exact_turn(9));
  TEST_ASSERT_FLOAT_WITHIN(1e-3, 0.3497, odds::exact_turn_or_river(9));
}

void test_tournament() {
  TEST_ASSERT_EQUAL_INT(3, odds::tickets(1350, 1000));
  TEST_ASSERT_EQUAL_INT(0, odds::tickets(900, 1000));
  TEST_ASSERT_EQUAL_INT(0, odds::tickets(1099, 1000));
  TEST_ASSERT_EQUAL_INT(500, odds::bold_bet(1000, 2, 5));
  TEST_ASSERT_EQUAL_INT(205, odds::bold_bet(1015, 5, 5));
  TEST_ASSERT_EQUAL_INT(30, odds::bold_bet(1000, 35, 5));
  TEST_ASSERT_EQUAL_INT(0, odds::bold_bet(-10, 2, 5));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_totals);
  RUN_TEST(test_hard);
  RUN_TEST(test_soft);
  RUN_TEST(test_pairs);
  RUN_TEST(test_three_cards);
  RUN_TEST(test_blackjack_and_splits);
  RUN_TEST(test_categories);
  RUN_TEST(test_comparisons);
  RUN_TEST(test_equity);
  RUN_TEST(test_verdict);
  RUN_TEST(test_roulette);
  RUN_TEST(test_dice_and_outs);
  RUN_TEST(test_tournament);
  return UNITY_END();
}
