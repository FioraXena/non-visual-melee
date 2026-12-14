# 05 Collection

Status: needs-triage
Type: feature
Blocked by: 01, 03

Spec, Collection: the count on entry, each trophy's name as the cursor moves (`tylist.c`).

## Comments

- 2026-12-13 (Claude Code): `tylist.c` turned out to be the Gallery's trophy list, not the
  Collection. The Collection (scene 0x0D, `tydisplay.c`) is a table the owned figures stand on, to
  arrange, and it does not load the trophy name tables. The draft pull request gives it its
  opening with the count only; names wait for spec question 6. Melee Access names them from the
  save's trophy words ("On the table: Mario, Lakitu.").
