# Research: MG-3335

## R1 Where the layers go
- Decision: a new `--what layers` value on the existing command.
- Rationale: it keeps every existing reply byte-identical and reuses readDoc and the input records.
- Alternatives considered: a new command (rejected: it would duplicate the input handling).

## R2 Heard and seen
- Decision:
  - seen: metadata and notation;
  - heard: notes, timing, programs and controllers, including SysEx.
- Rationale: these are the source asks' words ("what a performer hears versus what a scorer sees", CX011-0006). SysEx can
  retune or reset a synthesizer.

## R3 Notes across tracks
- Decision: notes are compared across all tracks, with no track in the key.
- Rationale: a track rename or reorder must not count as a sound change (CX007-0023).
- Note: MG-3334's events keep the track in their key; the two answer different questions.

## R4 The outcome field
- Decision: keep `outcome` as identical or different, and add `layer_outcome`.
- Rationale: the mg.smf.diff/1 schema lists outcome as an enum of those two values, and readers depend on it.
