# Research: MG-2206

## R1 Window content source
- Decision: reuse `buildScopedContext` (MG-488) for the window on the edited song and for the changed bar on the base song.
- Rationale: one set of privacy rules (private tracks, private regions, names, metadata); the same compact note rows.
- Alternatives: a new serializer (duplicates privacy rules, risk of drift); MG-3589 verb text (whole chart song, rejected).

## R2 What counts as a change
- Decision: notes (onset bar, duration, pitch, velocity, articulation, locked) and controller events per track, by the bar of
  their tick, on shared (non-private) tracks only. Chords and sections are context.
- Rationale: the ledger names a one-bar note edit; chords change through other routes.
- Alternatives: whole canonical event hash per bar (would include chords; ambiguous for multi-bar chords).

## R3 Stale refusal point
- Decision: refuse at build time (head given and different) and again at send time (`sendBarDiff` checks the head
  first; the provider is not called when it differs).
- Rationale: the branch can move between build and send; MG-366 shows stale agents must not overwrite later edits.

## R4 Marker design for the test
- Decision: unique note durations per bar (7010..7120, 8010..8120).
- Rationale: they appear only in note rows; numbers such as tempo (120), ppq (480) and bar indices cannot collide.
