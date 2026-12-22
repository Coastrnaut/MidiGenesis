# Research: MG-3314

- Decision: build on note ids and full Note equality rather than the MG-498 diff. Rationale: MG-498's NoteField has no
  articulation or lock field, and its diff entry is per note, not per field count; the new review counts every Note
  field. Alternative: extend MG-498 (a passed feature; rule 8 says a change to it is a new id, and its contract would
  change).
- Decision: controller events compared per (tick, type, a) key. Rationale: they have no ids; this makes a value change a
  change, not a remove plus add (clarification 2).
- Decision: doubling by onset and pitch class/octave (clarification 3). Drum tracks (role Drums or Percussion, channel 9)
  are skipped because pitch on a drum track names an instrument.
- Decision: AC-5 is tested on the composer workbench Reject in the Studio 2.0 shell, whose `selection()` is the shared
  selection the roll and timeline write (test_context_inspector uses it the same way). Reject never touches the
  selection today, so this is a proof test.
- Existing proof for AC-1: `core.ab_audition` (MG-500): the candidate's channel, program, mute, solo, volume and pan
  are the original's for every shared track, and the same preview mix reaches both.
