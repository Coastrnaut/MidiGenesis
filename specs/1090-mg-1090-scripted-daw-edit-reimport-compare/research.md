# Research: Scripted DAW edit and reimport compare

## R1 Separating a host-free part
- Decision: the delta check (Part A) is independent of the host and implemented now; the host step (Part B) is planned and
  left open until the owner's REAPER install.
- Rationale: lead brief ("implement only a host-free part if the plan cleanly separates one"); master plan 3.5 requires
  the comparison to be "independently computed".

## R2 Host edit API
- Decision: REAPER ReaScript `MIDI_GetNote`, `MIDI_SetNote` (noSort true), then `MIDI_Sort` (master plan 3.5, ReaScript API
  documentation). Export: the host's Export Project MIDI action; if not scriptable in the installed version, recorded `unavailable` (no manual step; amendment 001-no-manual-daw.md).
- Rationale: documented calls; a custom writer is not a host export (spec FR-007).

## R3 The edit
- Decision: pitch +1 on note 0 of the first track with notes (−1 at 127).
- Rationale: deterministic, in range, no timing change, so any timing difference is unexplained.

## R4 Edit description syntax
- Decision: `TRACK:INDEX:FIELD:AMOUNT`, parsed from the right; `none`.
- Rationale: one shell-safe argument (a `|` would be a pipe in cmd).

## R5 Fixtures
- Decision: before = MG-1088 `odd_meter_schema2/reports/odd_meter.json` (read only); after = a committed copy with Keys note
  0 pitch 61; planted rows edit `after.json` at test time.
