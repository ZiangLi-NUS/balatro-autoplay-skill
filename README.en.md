# balatro-autoplay-skill

[中文](README.md)

A skill that lets Claude play Balatro:

- **Advice**: give it your hand, jokers and target, and it works out the chance to beat the blind for every play and discard. The game does not have to be open.
- **Autoplay**: it controls the Steam version on a Mac, from choosing a deck to winning the run.

## Results

77 runs were played while this skill was developed: 64 wins (83%), 79 minutes per run on average, and White Stake won with all 15 decks.

| Stake | Runs | Wins |
|---|---|---|
| White | 12 | 10 |
| Red | 10 | 10 |
| Green | 9 | 9 |
| Black | 10 | 9 |
| Blue | 11 | 8 |
| Purple | 8 | 8 |
| Orange | 11 | 7 |
| Gold | 6 | 3 |

Those runs used a strategy that kept changing and solvers written for each run. The general solver in this repository was rewritten afterwards. It has been checked against real scores but has not yet been used for a complete run.

## Install

1. Choose Code, then Download ZIP on this page, and unpack it.
2. Compress the `balatro-autoplay` folder inside it to a zip file (the folder itself, not the files in it).
3. Upload that zip to Claude; [this article](https://support.claude.com/en/articles/12512180-use-skills-in-claude) shows where.

If you only use Claude Code, copy the `balatro-autoplay` folder to `~/.claude/skills/` instead.

Requirements:

- Advice: Claude can run commands and has a C++17 compiler.
- Autoplay: a Mac, the Steam version of Balatro in English, and computer use in the Claude desktop app.

While it plays, Claude needs the mouse for itself and asks for permission first. A run takes one to two hours and uses a lot of tokens: the last three runs took 121 to 145 requests each.

## Use the solver on its own

```bash
c++ -O3 -std=c++17 -pthread -o balatro_solver balatro-autoplay/scripts/balatro_solver.cpp
./balatro_solver advise --hand "AH,KH,9H,5H,2S,3C,7D,8C" --target 280 --hands 1 --discards 1
```

```
DISCARD  2S 3C 7D 8C                        win  64.6% (+-1.2)
```

The chance comes from random simulation, so it moves by a point or two between runs. `./balatro_solver help` lists all options, `./balatro_solver jokers` the supported jokers. Run the tests (18 real scores, 26 hand-calculated rules) with `bash tests/run_tests.sh`.

## Limits

- Screen positions were measured on one Mac. `references/ui-coordinates.md` starts with how to calibrate them.
- The solver does not simulate destroyed or copied cards, or the growth of a few jokers. Random effects such as lucky cards use their average.
- For a joker that is not supported, enter its current bonus as `X:`, `Mult:` or `Chips:`.

## Notice

Unofficial project, not affiliated with LocalThunk or Playstack. It contains no artwork, music or code from the game, and you need your own copy to play.

## License

Copyright (C) 2026 the balatro-autoplay-skill authors

Licensed under [GPL-3.0](LICENSE). You may use, change and redistribute it, but if you distribute a modified version you must publish its source code under GPL-3.0 as well.
