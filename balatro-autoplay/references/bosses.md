# Boss blinds

Look the boss up in the first shop of the ante (Run Info, Blinds). Base targets: a boss needs 2x the ante's base unless noted.

"Solver" says how to tell the solver about it. For all others pass the hands, discards, hand size and target shown on screen.

| Boss | Effect | What to do | Solver |
|---|---|---|---|
| The Hook | Discards 2 random held cards per hand played | Win in few hands; do not rely on held steel or Baron | `--boss` |
| The Ox | Playing the most played hand sets money to $0 | Play another type, or spend the money before | type to avoid is yours to check |
| The House | First hand is face down | See "Face-down cards" | |
| The Wall | 4x base | Needs twice the usual score: save upgrades for it | |
| The Wheel | 1 in 7 cards is drawn face down | See "Face-down cards" | |
| The Arm | Lowers the level of each hand type played | One big hand beats several small ones | `--boss` |
| The Club, Goad, Head, Window | Clubs, Spades, Hearts, Diamonds are debuffed | A flush build in that suit needs a second suit, or reroll the boss | `--boss` |
| The Fish | Cards drawn after a play are face down | Prepare with discards, then play as few hands as possible | |
| The Psychic | Every play must have 5 cards | Always add filler cards | `--boss` |
| The Water | 0 discards | Good time for Mystic Summit; plays do the digging | `--discards 0` |
| The Manacle | -1 hand size | Dangerous for straights in ante 1 | `--hand-size` |
| The Eye | No repeated hand type | Plan the order: strongest types first | `--boss --used` |
| The Mouth | Only one hand type | Decide the type before the first play | `--boss --used` |
| The Plant | Face cards are debuffed | Play numbers | `--boss` |
| The Serpent | Always draws 3 cards after a play or discard | Discard one card at a time: the hand grows by 2 each time | `--boss` |
| The Pillar | Cards played earlier this ante are debuffed | Skip the small and big blinds before it | mark cards `+debuffed` |
| The Needle | Only one hand, 1x base | Use every discard first | `--hands 1` |
| The Tooth | Lose $1 per card played | Matters for Bull and Bootstraps | `--boss` |
| The Flint | Base chips and mult are halved | Strong jokers matter more than levels | `--boss` |
| The Mark | Face cards are face down | See "Face-down cards" | |
| Amber Acorn | Flips and shuffles the jokers | See below | |
| Verdant Leaf | All cards debuffed until a joker is sold | Bring a cheap joker to sell first | `--boss` until sold |
| Violet Vessel | 6x base | Three times a normal boss: look at it two shops ahead | |
| Crimson Heart | One random joker is disabled each hand | Spread the power over several jokers; play when a weak one is off | `--boss`, tag the disabled one `/off` |
| Cerulean Bell | One card is always selected | Include it in the plan: straights and flushes may need it | `--boss --force CARD` |

The Boss Tag and the Director's Cut voucher ($10) reroll the boss. Both are worth it when the boss disables the build.

## Face-down cards

Sorting still works on hidden cards, and that reveals them:

1. Sort by rank. A hidden card between a nine and an eight is a nine or an eight.
2. Select one hidden card, then sort by suit. The raised card's new place shows its suit.
3. Click an empty area to deselect and repeat for the next card.

Discards draw face-up cards for The House, so discarding five unknown cards is often the simplest answer.

## Amber Acorn

The jokers are face down and shuffled but can still be dragged.

- Half Joker and other odd-sized jokers are recognisable by the shape of the card back.
- Play one safe hand and compare its exact score with the solver for the possible orders.
- If only xMult jokers depend on order, their order among themselves does not matter. Only Blueprint's right neighbour does.
