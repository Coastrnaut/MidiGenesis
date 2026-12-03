# MG-202 FR-006: locked section material (Round 5 lock-enforcement fix)

Defect: at commit a locked section was compared only as its `Section` record (label, type, start bar, bars, energy,
tension, locked). A whole-score change that rewrote notes inside its bars, keeping the record, passed
`orch::lockViolations` and so every commit path that uses it (workspace service, command contract for cli/gui/mcp,
agent patches, result ingestion, workbench bridge).

Rule now enforced (`src/orchestration/state.cpp`, documented in `include/midigenesis/orchestration/state.h`): a locked
section also locks the material in its bar range `[barToTick(startBar), barToTick(startBar + bars))` of the base
score's time map, on every track, with the MG-443 region-lock bounds (`regionMaterialChanged` in
`src/core/region_locks.cpp`):

- notes whose sounding interval `[start, start + max(duration, 1))` overlaps the range: none may be added, removed,
  moved or altered. A note crossing the section boundary is protected (also a note extended to cross into it); a note
  ending exactly at the section start is not;
- controller events with a tick in the range;
- chords whose interval overlaps the range.

Material outside the range may change. The violation is reported as `section:<label>`; the person's lock change that
unlocks the section (exempt key `section:<label>`) lets the same change through, as before.

The recorded MG-202 spec is left byte-identical: editing it makes the gated MG-202 evidence stale
(`governance.round2_audit` and the round migration checks). FR-006 already requires every locked section to be
"present and identical"; this rule makes that hold for its material.

Evidence

- `round5-section-lock-red.log`: core check before the fix (workspace service accepted the edit).
- `round5-section-lock-red-cli.log`: `midigenesis_ws command change.commit` exited 0 instead of 7 before the fix.
- `round5-section-lock-ctest-core-release-final.log`, `round5-section-lock-ctest-release-targeted-final.log`: after.
