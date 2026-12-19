# Research: MG-1521

- Decision: pair note-on/note-off from `midi::readSmf` events in the test (a note-on with velocity 0 counts as a note-off; first-in
  first-out per channel and key). Rationale: independent of the score import (`smfToComposition`), which the re-import check uses.
  Alternative: the external oracle `mg_oracle_smf` through a CMake script; more moving parts for the same evidence.
- Decision: three different keys. Same-key overlaps are the MG-830 rewrite rule and are out of scope (spec Edge Cases).
- Finding (code read): `compositionToSmf` emits note events per note from `Note::start` and `Note::end()`; nothing groups notes by
  start, so no change is expected.
