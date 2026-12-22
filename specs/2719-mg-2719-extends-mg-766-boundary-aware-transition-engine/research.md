# Research: MG-2719

## R1 Where the cue goes
- Decision: fill `StrategyInput::form` (MG-673 `FormCue`) in `regenerateRegion` before `reg.run`, only with the flag.
- Rationale: the engines already read it (narrative_energy tension shift, phrase_architecture cadences) when the MGL
  compiler fills it; regeneration simply never filled it.
- Alternatives: a new cue type (rejected: duplicates FormCue).

## R2 Which notes are shaped
- Decision: the fresh candidates after the protection filter, before the context/listen steps and the collision rule.
- Rationale: kept and protected notes never change (FR-005 of MG-1059); the post-check still runs.
- Alternatives: shape the final track (rejected: could move kept notes).

## R3 Boundary definition
- Decision: span end tick == a section's end tick (startBar + bars) for the section holding bar endBar - 1, and a
  section starts at that bar (the next one in song order). Section lookup: first section in song order containing a bar.
- Rationale: matches "named section boundary" and MG-766's `sectionIndex + 1 < sectionCount` rule.

## R4 Held-out guard
- Decision: extend tier A with regen_form.{h,cpp} and tier B with src/generators/edit.cpp; the guard's planted
  self-tests already prove each pattern is caught; ac03 runs the guard with a planted copy of regen_form.cpp too.
- Rationale: edit.cpp names none of the held-out functions (checked by grep).
