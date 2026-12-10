#include "games.h"

// The home menu, in order. To add a game, write src/game_<name>.cpp with a
// Screen subclass and a factory that returns it, then declare the factory and
// list it here.
// The first game is the one the app opens after the splash.
Screen& blackjack_game();
Screen& chips_game();
Screen& plan_game();

namespace {

Screen& (*const kGames[])() = {
    blackjack_game,
    chips_game,
    plan_game,
};

}  // namespace

size_t game_count() { return sizeof(kGames) / sizeof(kGames[0]); }

Screen* game(size_t i) { return i < game_count() ? &kGames[i]() : nullptr; }
