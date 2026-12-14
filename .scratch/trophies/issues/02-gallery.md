# 02 Gallery

Status: ready-for-human (draft pull request; needs a build and a play test)
Type: feature
Blocked by: 01

Spec: "What each screen says", Gallery; "Settings". The snapshot's selected trophy and count;
the names, game text and games from `SdToy.usd` / `SdToyExp.usd`; descriptions from issue 03.

## Comments

- 2026-12-13 (Claude Code): Implemented as the spec's "What the draft pull request does":
  `trophy_speech.cpp` with `test_trophy_speech.cpp` (10 tests, passing, built with clang-cl on
  x86-64 against the same sources), `a11y_game_trophy_view` / `a11y_game_trophy_string` /
  `a11y_game_trophy_count` in `game_access.c`, the hook in `toy.c`, the getter in `tylist.c`.
  `toy.c`, `tylist.c` and `game_access.c` parse cleanly with clang-cl (bar the GCC-only struct
  checks); `hooks.cpp` parses bar SDL, which this machine lacks. The game was not built or run:
  the same behaviour was confirmed by ear in Melee Access on Dolphin (opening with the count, L/R,
  the list, choosing a row).
