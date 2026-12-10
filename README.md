<p align="center">
  <img src="docs/assets/cover.png" alt="Casino Coach: an M5Stack M5Tough showing a green HIT verdict, next to the three taps (your card, your card, the dealer's card) and the six verdicts HIT, STAND, DOUBLE, SPLIT, BLACKJACK! and BUST" width="100%">
</p>

<h1 align="center">Casino Coach</h1>
<p align="center"><em>A pocket blackjack coach for play-money casino nights, on the M5Stack M5Tough.</em></p>

<p align="center">
  <a href="#how-it-works"><img src="https://img.shields.io/badge/input-3%20taps-1f6feb?style=flat-square" alt="Input: 3 taps"></a>
  <a href="#hardware"><img src="https://img.shields.io/badge/wiring-none%20required-2ea44f?style=flat-square" alt="Wiring: none required"></a>
  <a href="#tests"><img src="https://img.shields.io/badge/tests-13%20native-6e7781?style=flat-square" alt="13 native tests"></a>
</p>
<p align="center">
  <img src="https://img.shields.io/badge/M5Stack-M5Tough-2C3E50?style=flat-square" alt="M5Stack M5Tough">
  <img src="https://img.shields.io/badge/ESP32-Core2-E7352C?style=flat-square&logo=espressif&logoColor=white" alt="ESP32">
  <img src="https://img.shields.io/badge/PlatformIO-build-F5822A?style=flat-square&logo=platformio&logoColor=white" alt="PlatformIO">
  <img src="https://img.shields.io/badge/C%2B%2B-Arduino-00599C?style=flat-square&logo=cplusplus&logoColor=white" alt="C++">
  <a href="LICENSE"><img src="https://img.shields.io/github/license/jacedeno/m5tough-casino-coach?style=flat-square" alt="License"></a>
  <img src="https://img.shields.io/github/last-commit/jacedeno/m5tough-casino-coach?style=flat-square" alt="Last commit">
</p>

## Overview

Casino Coach turns an **M5Stack M5Tough** into a blackjack coach for someone who has never
played. Tap your two cards and the dealer's up card, and the screen answers with one big,
colored word, plus the gesture to make at the table:

| Screen | Means | At the table |
|---|---|---|
| **HIT** (green) | Take another card | Tap the felt behind your cards |
| **STAND** (red) | Take no more cards | Wave your hand flat over your cards |
| **DOUBLE** (yellow) | Double the bet, get exactly one card | Put a matching bet next to yours |
| **SPLIT** (blue) | Split a pair into two hands | Put a matching bet next to yours |
| **BLACKJACK!** | Ace and a ten on the first two cards | Nothing: it pays 3 to 2 |
| **BUST** | Over 21, the hand is lost | Nothing |

It is meant for **play-money** casino nights: company parties, fundraisers, family game
nights. It does not count cards and gives no edge over the house; basic strategy only cuts the
house edge to about half a percent, and the coach makes sure you never play a hand badly.

## How it works

The coach has three screens, reached from the home menu (`< HOME`):

- **Blackjack** (opens after the splash): three taps for your two cards and the dealer's up
  card, then the verdict. `+ CARD` adds the card you were dealt and asks again, until STAND
  or BUST. Pairs that split become two hands (`HAND 2 >`). `UNDO` steps back one tap,
  `NEW HAND` clears the table.
- **Chips**: the play-money stack, with +/− 25, 100 and 500 buttons, the net result and the
  raffle tickets it is worth. Kept in NVS, so it survives a reboot. `RESET`, then `CONFIRM`,
  goes back to the starting stack.
- **Prize plan**: for a night where only the top winners get a prize. Enter what you have and
  your goal, and it tells you how big to bet so that 1, 2 or 3 winning hands get you there,
  plus the tips for playing bold late in the night.

There is no camera on purpose: reading cards with a device is exactly what real casinos ban.
You enter every card by hand.

### Strategy

The chart in [`lib/casino/src/blackjack.cpp`](lib/casino/src/blackjack.cpp) is standard basic
strategy for the most common casino-night table:

- 4 to 8 decks, dealer **hits soft 17**
- double after split allowed, no surrender
- insurance: never

`DOUBLE` falls back to HIT and `X` (double or stand) to STAND once a hand has three or more
cards, as at a real table.

## Hardware

- **M5Stack M5Tough** (K034): ESP32, 320×240 touchscreen, 16 MB flash. Nothing to wire.
- It builds with the Core2 board definition, so an M5Stack Core2 should run it too; only the
  M5Tough has been tested.

## Build and flash

[PlatformIO](https://platformio.org/) builds, tests and flashes it:

```bash
pio test -e native            # strategy and odds tests, on the host
pio run -e m5tough            # build the firmware
pio run -e m5tough -t upload  # flash it
```

Flashing replaces whatever the device runs now. To keep it, read the whole flash first with
[esptool](https://github.com/espressif/esptool) (v5 syntax), and write it back afterwards:

```bash
esptool --chip esp32 -p /dev/ttyACM0 -b 921600 read-flash 0 0x1000000 backup.bin
esptool --chip esp32 -p /dev/ttyACM0 -b 921600 write-flash 0x0 backup.bin
```

## Configuration

| What | Where | Default |
|---|---|---|
| Starting stack | `kStartStack` in [`src/games.h`](src/games.h) | $1,000 |
| Raffle tickets | `tickets()` in [`lib/casino/src/odds.cpp`](lib/casino/src/odds.cpp) | 1 per $100 won over the starting stack |
| Prize-plan goal | `enter()` in [`src/game_plan.cpp`](src/game_plan.cpp) | double the starting stack, rounded up to $100 |

The stack itself is set on the device, in the Chips screen.

## Tests

`pio test -e native` runs 13 Unity tests on the host: hand totals, the strategy chart,
three-card hands, blackjack and splits, the verdicts, and the poker, roulette, craps and
prize-plan math. The library in [`lib/casino`](lib/casino) is plain
C++ with no Arduino dependency, which is what makes that possible. It also carries Hold'em
hand ranking and equity, roulette and craps math that is tested but not on the menu.

## Player's guide

[`docs/guide.html`](docs/guide.html) is an illustrated one-page guide for the person at the
table: the device and its three taps, a top view of a blackjack table, what to do at the table
and on the Tough for each verdict, a full example hand, what the dealer says, the prize plan
with a bet calculator, and the full strategy chart. Download it and open it in a browser, or
on a phone. The same guide in Spanish: [`docs/guide-es.html`](docs/guide-es.html).

<p align="center">
  <img src="docs/assets/guide-device.png" alt="The guide's opening: the Tough showing HIT, and the three taps that enter a hand" width="100%">
</p>

<table>
  <tr>
    <td width="50%" valign="top"><img src="docs/assets/guide-table.png" alt="A blackjack table seen from above, numbered: the dealer's face-up and hidden cards, the dealer, your two cards and your betting circle, next to the nine steps of a hand in order"></td>
    <td width="50%" valign="top"><img src="docs/assets/guide-verdicts.png" alt="Six verdict cards, HIT, STAND, DOUBLE, SPLIT, BLACKJACK! and BUST, each with what to do at the table and what to tap on the Tough"></td>
  </tr>
</table>

<p align="center">
  <img src="docs/assets/guide-chart.png" alt="The basic-strategy chart the Tough carries: hard totals, soft hands and pairs against the dealer's card from 2 to ace, colored by hit, stand, double and split" width="100%">
</p>

The images are rendered from the HTML sources (the guide and
[`docs/assets/cover.html`](docs/assets/cover.html)) with headless Chrome:
`uv run --with playwright python scripts/render-images.py`.

## Limitations

- After a DOUBLE verdict, `+ CARD` assumes you did double: the hand takes exactly one more
  card and ends. If you hit instead, start a `NEW HAND` with your current total.
- The chart assumes the table rules above. A table where the dealer stands on soft 17 differs
  in a handful of cells.

## License

[MIT](LICENSE)
