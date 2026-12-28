---
name: balatro-autoplay
description: Play Balatro (小丑牌) on Steam for Mac through computer use - win runs, climb stakes and unlock decks - and work out the best play or discard for any Balatro hand with a bundled solver. Use this whenever the user asks to play, continue, pause or win Balatro runs, clear decks or stakes, asks "which cards should I play or discard", wants a hand's exact score or the chance to beat a blind, or asks about joker order, boss blinds, tags or shop choices in Balatro, even if they only send a screenshot of a hand.
license: GPL-3.0-only (full text in LICENSE)
compatibility: Playing needs computer-use tools with full-screen control and the Steam version of Balatro on a Mac. The solver needs a shell and a C++17 compiler, and works without the game.
---

# Balatro autoplay

Two jobs, usable separately:

- **Advise**: the user shows a hand or a shop and wants to know what to do. Use the solver and the references; no computer control needed.
- **Play**: drive the Steam game on the user's Mac and win runs.

Reference files, read when needed:

| File | Read it when |
|---|---|
| `references/ui-coordinates.md` | before the first click of a session |
| `references/strategy.md` | starting a run, choosing what to skip or buy |
| `references/bosses.md` | in the first shop of each ante, once the boss is known |
| `references/scoring.md` | ordering jokers, or a score differs from what you expected |

## The solver

Mental arithmetic loses runs: multipliers stack in order, and the best discard is often not the obvious one. Build once per session, outside the skill folder:

```bash
c++ -O3 -std=c++17 -pthread -o /tmp/balatro_solver scripts/balatro_solver.cpp
/tmp/balatro_solver help      # all options
/tmp/balatro_solver jokers    # modelled jokers and what their :value means
```

```bash
# What should I do with this hand? (numbers exactly as shown on screen)
/tmp/balatro_solver advise --hand "AS,9S,6H,6C,6D,4H,3S,2C" --deck abandoned \
  --target 450 --hands 4 --discards 3 --hand-size 8 --money 4 \
  --jokers "Ramen:1.86,Bootstraps/holo" --levels "ST3,FL2" --out "" --boss "The Hook"

# Exact score of one play, cards in the order they will be played
/tmp/balatro_solver score --play "AC,TS,9C,8C,7C+glass" --held "KD" --levels SF8 --money 40 --jokers "..."

# Chance to beat a blind before it is dealt: use it to decide skip or play, or to compare two purchases
/tmp/balatro_solver odds --target 22000 --deck deck.txt --jokers "..."
```

How to get good answers from it:

- `--target` is the points still needed, not the blind's total.
- `--out` lists every card already played or discarded this round. Without it the solver draws cards that are gone.
- Keep the full deck in a text file, one line per suit, and edit it whenever a card is added, removed or enhanced. Compare it with the in-game deck view once per ante.
- Jokers go left to right as on screen, with their current value (`Ramen:1.73`, `Hologram:2.5`). For a joker that is not modelled, use `X:`, `Mult:` or `Chips:` with its current bonus.
- Differences smaller than the shown +- are noise. Above about 95% take the top line and move on; more precision only costs time.
- After the first scoring hand of each ante, compare the real score with `score`. A mismatch means an input is wrong (joker value, level, order), and every later answer would be wrong too.

## Playing a run

**Before starting**, agree with the user on the goal (deck, stake, how many runs) and when to stop, and tell them that they cannot use the mouse meanwhile. Ask for access to Balatro and Steam and for full-screen control: background clicks work on cards, but shop buttons (BUY, USE, SELL, OPEN) often ignore them. Mute the game and set Game Speed to 4 only if the user agrees, since both change their settings.

**Each blind**

1. Zoom on the hand and read every card, including enhancement, edition and seal.
2. Run the solver. Play the top line, or skip it when the choice is obvious (one hand clearly wins).
3. Click the cards, then zoom on the left panel: the hand name shown there confirms the selection. Only then press Play or Discard.
4. After the hand, read the score and the new cards in the same batch.

**Each shop**

1. In the first shop of an ante, open Run Info, then Blinds: read the boss and both skip tags before spending anything. A joker or suit the boss disables is wasted money.
2. Hover over an item to read its tooltip before buying. Similar-looking jokers have cost runs.
3. Buy what raises the chance to beat the next boss, then keep $25 for the full $5 interest when nothing does.
4. Reorder jokers after every purchase: +Chips and +Mult to the left, xMult to the right.

**Skipping.** Skipping small and big blinds for good tags, and fighting mostly the bosses, was the fastest way to win once the build could beat the next boss. `references/strategy.md` says when it is safe.

**After a win** choose New Run, never Endless Mode, unless the user asks for it. After a loss, note the cause in one sentence and start again or stop, as agreed. After two or three losses in a row on one deck and stake, leave it for later and say so.

## Saving time and tokens

- One batch per decision: select, verify, act, wait, read the result. Independent work (running the solver, writing the log) goes in parallel with it.
- Prefer `zoom` on a small region over full screenshots. A full screenshot can return a very long list of windows along with the picture.
- Wait for animations inside the batch instead of polling; typical waits are in `references/ui-coordinates.md`.

## Mistakes that cost runs

- **Selling the wrong joker.** Clicking a joker opens its SELL button on top of its neighbour. Never click a second joker while one is selected. Click the same joker again to deselect it, and zoom before pressing SELL.
- **Buying with full slots.** BUY does nothing when joker or consumable slots are full; sell or use something first.
- **Old positions.** Card spacing changes with hand size, and items move when one is bought. Zoom again after each change.
- **Reaching ante 6 with only flat jokers.** Have at least two xMult sources by ante 6 or 7.

## When the user says pause

Finish an open pack, then Options, Main Menu: the game saves the run by itself. Open Play once to check that "Continue" shows the run. Quit the game only if asked. Write down the state (deck, stake, ante, hand, jokers, money), release control of the screen, and report.

## Keeping a record

Log one CSV row per blind (`run,ante,blind,boss,target,score,hands_used,discards_used,result,note`) and one per run (deck, stake, result, ante, minutes, best hand, most played hand, core jokers, seed). Read numbers from the screen, never write a predicted score. After each run send a short summary: deck, stake, result, minutes, best hand, what decided it, running win rate.
