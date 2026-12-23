# Amendment 002: the full lock rule for `shape` (lead, 2026-12-13 02:20)

Corrects amendment 001 FR-008. A locked section protects notes, controller events and chords in its bars on every
track (src/core/region_locks.cpp; `orch::lockViolations`).

- **FR-008 (replaced)**: `midigenesis shape` refuses a locked track (`shape.locked`). Every note that is locked or sounds
  in a locked section comes back exactly as given, with or without control options. `--tempo-map`, `--pedal` and
  `--expression` are refused while any section is locked (`shape.locked_section`, exit 5, nothing written): a tempo,
  pedal or CC11 value set before the locked bars still sounds in them. Restoring the values at the locked bars may come
  later. Just before saving, the song before and after the change go through the shared lock check of MG-3558
  (`refuseLocked`, `orch::checkLocksBeforeSaving`): a change to locked tracks, notes, sections, region locks of
  `locks.regions`, or to the tempo, metre, key or controllers in force in locked bars is refused (`locks.refused`, exit 5,
  nothing written). Amendment 001's "pedal and CC11 are allowed" is withdrawn.
- **Tests**: `cli.shape_expression` part 7 (locked section without controls: its notes unchanged, others shaped;
  `--pedal` and `--expression` with a locked section exit 5; a region lock on bar 1 exits 5). Written, not run.
- The same final check is in `restyle` (test `cli.restyle` part 5) and `harmonize`.