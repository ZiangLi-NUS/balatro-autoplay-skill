# Scoring

Score = chips x mult, rounded down. The order of steps matters because additions before a multiplication are worth more.

## Order of steps

1. Base chips and mult of the hand type at its level. The Flint halves both here.
2. Scoring cards, left to right. For each trigger: card chips, +mult, glass x2, the card's edition, then jokers that react to that card (Photograph, Smiley Face, Fibonacci ...) from left to right.
3. Cards held in hand, left to right: steel x1.5, Baron, Shoot the Moon, Raised Fist.
4. Jokers, left to right. For each: foil +50 or holographic +10, then its own effect, then polychrome x1.5.
5. The Plasma Deck averages chips and mult at the end.

Consequences:

- Flat jokers go left, xMult jokers right. Polychrome counts as xMult.
- Glass and polychrome cards go last among the scoring cards, except with Hanging Chad or Photograph, which want the best card first.
- Retriggers repeat all of step 2 for that card: a glass card triggered three times is x8.
- Blueprint copies the joker to its right, Brainstorm the leftmost one.
- Dollars earned during scoring (gold seal) already count for Bull and Bootstraps in the same hand.

## Hand types

| Hand | Level 1 | Per level | Planet |
|---|---|---|---|
| High Card | 5 x 1 | +10, +1 | Pluto |
| Pair | 10 x 2 | +15, +1 | Mercury |
| Two Pair | 20 x 2 | +20, +1 | Uranus |
| Three of a Kind | 30 x 3 | +20, +2 | Venus |
| Straight | 30 x 4 | +30, +3 | Saturn |
| Flush | 35 x 4 | +15, +2 | Jupiter |
| Full House | 40 x 4 | +25, +2 | Earth |
| Four of a Kind | 60 x 7 | +30, +3 | Mars |
| Straight Flush | 100 x 8 | +40, +4 | Neptune |
| Five of a Kind | 120 x 12 | +35, +3 | Planet X |
| Flush House | 140 x 14 | +40, +4 | Ceres |
| Flush Five | 160 x 16 | +50, +3 | Eris |

Ace = 11 chips, face cards = 10. Bonus card +30 chips, mult card +4 mult, stone card +50 chips and always scores.

## Details that are easy to miss

- "Contains" is generous: a flush with two kings contains a Pair, so The Duo and Jolly Joker trigger. A full house contains a Pair, Two Pair and Three of a Kind.
- Debuffed cards still count for the hand type but add nothing when scored.
- With Four Fingers, a fifth card scores too if it belongs to the straight or the flush, including a second card of a rank in the straight.
- The Hook discards its two cards before scoring, so Ramen has already shrunk and held steel cards may be gone.
- Card Sharp needs the same hand type earlier in the round, so the first hand is the weak one.

## What the solver assumes

Lucky cards, Misprint and Bloodstone use their average. Hiker's growth, Vampire removing enhancements, Obelisk's reset, glass cards breaking and cards created mid-round are not simulated. Everything else in `balatro_solver jokers` follows the steps above.
