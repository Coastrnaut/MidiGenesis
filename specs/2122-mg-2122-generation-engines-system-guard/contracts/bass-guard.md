# Contract: bass guard (MG-2122)

Core (Qt-free, `midigenesis/evolution/melody_guards.h`):

- `kBassGuardsVersion = "mg.bass_guards.v1"`; `defaultBassGuardBands()` returns, in order, `bass_collapse` (alarm) and
  `bass_note_floor` (reject, floor 0.5), each with a non-empty source.
- `bassRegionLine(track, from, to)`: lowest note per onset in [from, to), sorted by start.
- `checkBassRegionGuards(after, before, regions)`: for each region on a Bass-role track with at least one note before:
  - ratio = notes after / notes before; ratio < 0.5 -> finding `bass_note_floor` (reject, `evolve.guard.bass_note_ratio`).
  - ratio < 0.5, or (notes after >= 4 and distinct after == 1 and distinct before >= 2) -> finding `bass_collapse`
    (alarm, `evolve.guard_alarm.bass_collapse`).
  - Order of findings: reject before alarm for a region; regions in input order.
  - Non-Bass tracks and regions with no notes before: no finding.

MCP `evolve.search`, guards on (default): the region guard step runs `mergeReports(checkRegionGuards(...),
checkBassRegionGuards(...))`; a reject code rejects the version (`rejected`, `rejected_gene`), alarm codes go to
`guard_alarms`. Guards off: the bass step does not run. The guards block keeps `version` `mg.melody_guards.v1` and its
five `bands`; its `note` names the bass guard (guards on only).
