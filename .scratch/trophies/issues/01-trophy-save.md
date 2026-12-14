# 01 The trophies save edit

Status: resolved (2026-12-13)
Type: task
Blocked by: none

Spec: `.scratch/trophies/spec.md`, "The save" and "Test saves".

## What

`make_save.py trophies TROPHY[,TROPHY...]`: each trophy named (a number 0 to 292, or `mario`) got
as the game gets one, a copy and the new mark, and counted; one already owned left as it is.
`show` prints the trophies.

## Done when

- `test_make_save.py` covers the edit, the count, an owned trophy left alone, both copies, refusals.
- A save made from a real one has Mario, and the game shows him in the Gallery.

## Comments

### 2026-12-13, implementation (Claude Code, for UnboundDara)

- `trophy_numbers`, `trophies_edit`, `describe_trophies`, the `trophies` subcommand with the
  shared options (`--out`, `--fresh`, `--play`), `show`'s trophies line; `test_trophies_edit`.
  `python tools/a11y/test_make_save.py` passes (Windows, Python 3.12). A first run caught "-1"
  read as trophy 1 (`_key` drops the minus); numbers are now read before the name key.
- Not run here: the build, ctest, `check_style.py` (Python only changed; no clang-format on this
  machine), `--play` (no `build/melee.exe`), drive scripts.
- Seen: `--fresh` a copy of the contributor's own NVM 0.3.0 save (5 trophies) gave 6, Mario new,
  both copies' checksums holding. The same edit, big-endian, on the GameCube save in Dolphin:
  the Gallery opened on Mario with his text, count 2.
- The contributor plays the release build, so their test launch is a batch file setting
  `MELEE_USER_DIR` / `MELEE_CACHE_DIR` to a test folder, as `--play` does.

### 2026-12-13, review (Claude Code, inline: correctness, conventions, tests, docs)

No fixes needed beyond the "-1" one above. Checked: a trophy named twice is got once; a trophy
with only bit 14 gets its copy and the new mark; the shared options, default `--out`
(`build/drive/trophies.gci`) and error paths match the other edits; `--help` and `CLAUDE.md`'s
"Driving the game" name the edit. Left for the maintainer: the spec's open questions; whether
`TROPHY_NAMES` should hold every name (read from `SdToy.usd` at run time instead).
Nothing committed: the contributor commits when they choose.
