# Research: MG-3437

## R1 Reuse MG-3436's cell rule
- Decision: `parseBarScope` and `locateCell` from smf_doc.h; the contract already says "shared with MG-3437".
- Alternatives: a second bar computation (would drift from MG-3436).

## R2 What counts as a change
- Decision: the note multiset difference (lost + added) over 6-tuples, split by cell membership in each file.
- Rationale: matches the existing `--what notes` counting (lost/added), so researchers read the same unit.

## R3 Different ticks per quarter note
- Decision: refuse with `studio.usage.target`.
- Rationale: an edit of a song keeps its resolution; rescaling would add rounding questions for no research need.

## R4 Fixtures
- Decision: build them in the test with `studio smf write` from small JSON documents (track names as 0x03 meta events),
  so no binary fixture is committed.
