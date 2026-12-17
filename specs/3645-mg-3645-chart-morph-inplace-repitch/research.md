# Research: MG-3645

## R1 Why chart-morph refuses
`chart_writer.cpp` accepts a strategy only when `gen::performanceEditor(id)` (an existing-part adapter) exists. The 13
ops have none; they are listed only in `policySelectorIds()` (match filters). All six sections of the repro were
refused for that reason (Music's correction: nothing morphed; the export was the unchanged parent).

## R2 Guide-and-map design
- Decision: run the op itself on the section and map existing notes to its pitches (rank within onset group; nearest
  for single notes), then snap to scale.
- Rationale: keeps each op's character (register targets, spacing, common tones, search line) while leaving timing and
  dynamics untouched; one adapter serves all 13 ops.
- Alternatives: re-implement each voicing rule over supplied chords (13 bespoke adapters, rejected); pitch-class only
  mapping at the original octave (loses register-aware and spacing behaviour, rejected).

## R3 Editor identity rule
`editPerformance` refuses any pitch change ("Editor changed an unapproved event or pitch"). For repitch ids only, the
rule becomes: id, start, duration and velocity unchanged; pitch may change. Every other editor keeps the old rule.

## R4 Reported no-ops (to confirm by measurement on a synthetic clavinet lane)
- `comp_block`: matches only supplied attacks within step/8 of the style's own hit positions on a sixteenth grid, caps
  gates with min(duration, gate) and sets the level on matches; clavinet stabs off the block hits get no match, and
  stabs shorter than the gate keep their duration.
- `ot_register_partition`: needs at least 3 distinct pitches in the section, caps durations at bar/beat/half beat
  (never binds on short stabs) and sets velocity bands; whether the change reaches the chart and CHART is measured.
