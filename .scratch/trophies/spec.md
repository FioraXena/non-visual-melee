# Trophies: the Trophies menu, Gallery, Lottery and Collection, with trophy descriptions

Status: proposal 2026-12-13 (contributed by UnboundDara; drafted with Claude Code), for the maintainer to agree.
A first slice (issues 01, 02 and the Collection's opening from 05) is in a draft pull request, built
and unit-tested only: the contributor's machine (a Windows ARM VM) cannot build or run the fork.

The contributor and their own project (Melee Access, a Dolphin-based companion that follows this
fork's features) agreed, and ask the maintainer to agree:

- The scope: the Trophies menu and everything under it, Gallery, Lottery and Collection.
- A short description of how each trophy looks, written by Claude from Gallery screenshots, read
  with the game's own text, which tells the character's story but not what the figure looks like.
- A test save with one trophy (Mario's) first, then one with every trophy; made by `make_save.py`.
- A setting: moving through trophies says the name only (default, less chatter) and a key reads
  the full text; or the full text as you move.

The wording is a first proposal for the play test to judge.

## Goal

A blind player can open every trophy screen, hear which trophy is in front of them and how many
they own, its game text and what it looks like, and use the Lottery knowing their coins, the coins
put in, the chance of a new trophy and what they won.

Vocabulary is `CONTEXT.md`. How the game's menus run and its game text: `docs/a11y/native-menus.md`.

## Scope

In:

- **The Trophies menu** (`MENU_KIND_TOY`: Gallery 0, Lottery 1, Collection 3): already named by
  the main menu tree's reader; confirm, nothing new expected.
- **Gallery** (`GS_TOY_GALLERY`, `src/melee/ty/toy.c`, `tydisplay.c`).
- **Lottery** (`GS_TOY_LOTTERY`, `src/melee/ty/tyfigupon.c`).
- **Collection** (`GS_TOY_COLLECTION`, `src/melee/ty/tylist.c`).
- **Trophy descriptions**: a plain text file of the 293, one block each (number, name,
  description), that a player can correct. Where it ships is open question 2.
- **`make_save.py trophies`** (done, issue 01).

Out:

- The 1-P trophy fall (`GS_REGEND_TOYFALL`) and Congratulations: their own feature.
- Turning and zooming the trophy in the Gallery: silent.
- Regions other than the US disc.

## What the game gives us

From the decomp and from a run of the real disc in Dolphin (Melee Access, 2026-12-13), whose
addresses are the decomp's GALE01 ones.

- **293 trophies**, numbered 0 to 292 (`TY_TROPHY_COUNT`).
- **Names**: `SdToy.usd`; the Gallery's name line is string id + 3 (`Toy_803063D4(id, 2, 0x128)`
  on a US setup): trophy 0 "Mario", 163 "Lakitu". The other lines use id + 0x129 and id + 0x24F
  (texts x14C, x150): the game's description and the games it appeared in.
- **The save** (`GmSaveData`): 0x468 s16 trophies owned (`gmMainLib_GetTrophyCount`); 0x46C a u16 per
  trophy (`gmMainLib_GetTrophyFlags`): low byte the copies owned, bit 15 the new mark set with the
  first copy (`Toy_SetUnlockState`), bit 14 another mark (82 trophies carry it on a fresh-ish save
  with five trophies; meaning to find). In 1-P and the Lottery the game works on a copy,
  `Toy26B8.trophy_flags`.
- **The screen's state** (`_Toy_804A26B8` as `Toy26B8`): `selectedIdx`, `selectedTrophyId`,
  `trophy_count`. Seen in Dolphin on entering the Gallery with the Mario save: 0, 0 (Mario), 2.
- **Scene numbers** seen: title 0x00, menus 0x01, Gallery 0x0B, Collection 0x0D (`scene_kinds.h`'s).
- **Text**: the info panel's four strings (`_Toy_803084A0`): name `Toy_803063D4(id, 2, 0x128)` in
  font slot 0, text `(id, 2, 0x374)`, first game `(id, 0x128, 0x37A)` and its system and date
  `(id, 0x24E, 0x380)` in slot 3. Only the Gallery loads SdToy and SdToyExp (`Toy_Scene_OnEnter`);
  the Collection does not, so it cannot name trophies from the game's tables.
- **Gallery controls** (Dolphin, 2026-12-13): L and R the previous and next trophy (the D-pad does
  not move); the stick, C-stick, X/Y and Z turn and zoom the figure; A on the info panel hides it
  (the free view) and B brings it back; B on the info panel opens the **trophy list**
  (`tylist.c`), sorted Normal, by game or A to Z, rows with the copies ("x 1"); A in the list
  chooses that trophy and closes it; B in the list leaves the Gallery for the Trophies menu.
- **The trophy list's state** (`_tyList_804A2AC0`, `TyListState`): `gobj` set while it is up and
  NULL once closed; `selectedIdx` a place in `Toy_sbss_804D6EDC`, the owned trophies in the
  Gallery's order, as is the figure view's `Toy_sbss_804D6EE0->selectedIdx`. Choosing a row closes
  the list a few frames before the figure view catches up.
- **The save's count** in Dolphin's RAM is at 0x8045C390 (GmSaveData at 0x8045BF28), not the
  0x8045C3C0 first worked out from the decomp.
- **The Collection** is a table the owned figures stand on, to arrange; its state is not mapped yet.

## Decisions (proposed)

### Hosting

As the other screens: a reader owned by `scene_speech` for the three trophy scenes, a snapshot in
`game_access.c` (`a11y_game_trophy_state`: scene, selected trophy, owned count, coins, coins put
in, chance, result), read only; words in a `trophy_speech.cpp` with unit tests.

### What each screen says

- **Gallery, on entry**: "Gallery. 2 trophies." then the trophy under the cursor.
- **Moving** ("name only", default): "Mario." The info key reads: the description, the game's
  text, then the games ("Donkey Kong, Arcade 1981"). "Full text": all of it as you move.
- **Lottery**: on entry the coins, the coins put in and the chance; each coin put in the new count
  and chance; the result, the trophy won and whether it is new.
- **Collection**: on entry the count; moving each trophy's name.
- Each line interrupts the one before.

### Settings

A switch in the accessibility settings, `trophy_text = name | full`, default `name`.

### What the draft pull request does

A first slice, to see whether the approach suits the fork before the rest:

- The scene table's Gallery and Collection lines lose "No speech yet."; the trophy reader adds the
  count: "Trophy gallery. 2 trophies." and "Trophy collection. 2 trophies."
- **Gallery, figure view**: the trophy in front, queued behind the opening, then each L or R
  interrupting: its name, the game's text and "Appears in: Donkey Kong, Arcade 1981." The full
  text as you move, for now: the name-only setting and the info key wait for questions 2 and 3.
- **The trophy list**: "Trophy list." on opening, then names only as the cursor moves; choosing a
  trophy says it in full once the figure view has caught up.
- Hooks: `pc_a11y_trophy_gallery_frame` at the start of `Toy_Scene_OnFrame` (the state the last
  frame left), and a getter `tyList_A11ySelected` beside the list's static state in `tylist.c`.
- Not yet: our descriptions (issue 03), the Lottery (04), the Collection's names (05).

## Open questions for the maintainer

1. Is the scope and the wording right; anything you'd change?
2. Where the descriptions ship: `resources/` beside the exe, or compiled in like the other names?
3. Which key reads the full text, so it clashes with nothing the screens use?
4. Bit 14 of the trophy word: do you know it?
5. Is a getter beside `tylist.c`'s static state acceptable, or would you rather a hook pass it?
6. The Collection names no trophies in the game's tables: load SdToy there for speech, or keep it
   to the count?

## Test saves

`python tools/a11y/make_save.py trophies mario` (issue 01): Mario's trophy got, from the fresh
save; `trophies 0,163,...` for any; `show` lists the trophies. `--play` as the other edits.

## Tests

- `test_make_save.py`: `test_trophies_edit` (done).
- Unit tests for `trophy_speech`; drive scripts with the Mario save and later the all-trophies save.
- Play test by ear.

## Docs

`docs/a11y/native-menus.md`: a "Trophies in detail" section; `CLAUDE.md`: the status line and
`make_save.py trophies` in "Driving the game"; the `verify` skill: the new scripts.
