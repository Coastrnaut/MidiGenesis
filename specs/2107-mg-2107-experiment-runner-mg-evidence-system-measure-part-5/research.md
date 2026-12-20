# Research: Region Lock panel and studio lock CLI agree (MG-2107)

## CLI shape

- Decision: keep `--kind region` and add `--scope` (default range), reusing `--section LABEL`, `--start-bar`, `--end-bar`
  and `--tracks`.
- Rationale: existing scripts and the catalogue example keep working; `--kind section` (a whole-section flag lock) stays a
  different lock kind.
- Alternatives considered: new kinds `region-section`, `region-track`, ... (five new kinds, harder to read).

## Section addressing

- Decision: `--section LABEL` resolves through the same section lookup `--kind section` uses (a repeated label is chosen
  with its `Label, bar N` form, MG-3561).
- Rationale: one way to name a section on the CLI; the panel's combo also shows labels.

## Parity map

- Decision: `lock add` and `lock remove` become `seam` (entry point arrange::addRegionLock / removeRegionLock, GUI hop
  src/gui/region_lock_panel.cpp) with Qt-free golden cases in the parity checker; `lock list` stays cli_only (the panel
  shows the list but has no list command).
- Rationale: the checker requires a golden case for each seam command; the Qt acceptance test covers the panel widgets.

## Golden test

- Decision: a Qt test that drives the panel's widgets offscreen on a StudioDocument and runs `studio lock add|remove` on an
  in-memory workspace seeded with the same song, comparing the stored region locks (id, scope, start, end, tracks, kinds,
  reason) after each step.
- Rationale: compares states, not texts; both surfaces start from equal songs.
