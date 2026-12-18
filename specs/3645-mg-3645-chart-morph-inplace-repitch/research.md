# Research: MG-3645

## R1 Why chart-morph refuses
`chart_writer.cpp` accepts a strategy only when `gen::performanceEditor(id)` (an existing-part adapter) exists. The 13
ops have none; they are listed only in `policySelectorIds()` (match filters). All six sections of the repro were
refused for that reason (Music's correction: nothing morphed; the export was the unchanged parent).

## R2 Guide-and-map design
- Decision: run the op itself on the section and map existing notes to its pitches (rank within onset group; nearest
  for single notes), then snap to scale.
- Rationale: keeps each op's character (register targets, spacing, common tones, search line) while leaving timing and
  dynamics untouched; one adapter serves all 29 ops.
- Alternatives: re-implement each voicing rule over supplied chords (29 bespoke adapters, rejected); pitch-class only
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
- Measured (catalog.mg3645_clavinet_noops: 24 single-note stabs of 54 ticks on sixteenth positions with small
  offsets, seed 1): `ot_register_partition` changes velocity on 24 of 24 notes, duration, pitch and onset on none;
  `comp_block` changes velocity on 4 of 24 (the stabs near its hit positions), nothing else. Neither editor is a no-op
  on such a lane: both edit velocity only, and the CHART score and role conformity Music read do not weigh velocity,
  so they stayed byte-identical. Resolution: not an editor defect. A chart-morph that changes nothing now says so at
  run time (`no_op` with op, code and reason, FR-014), and the in-place re-pitch mode (this feature) is the op family
  that changes pitch on a clavinet part.

## R5 Scope extension and overlaps (lead, 2026-12-17, decision 175)
- Decision: 29 ops (vl_*, search_*, expect_*, and the motif_* ops without an adapter). Ops with an existing adapter keep
  it (FR-010).
- Decision: same-pitch overlaps are trimmed (earlier note ends at the later onset), same-onset duplicates move to the
  nearest free scale pitch; trims are reported as `repitch_trims`; collisions with locked notes outside the section
  keep the original pitch. The note count never changes; the only refusal left is a same-onset group with no free
  scale pitch (`edit.repitch`, reported).
- Rationale: the chart writer refuses same-pitch overlaps; refusing the whole section would waste Music's runs.
