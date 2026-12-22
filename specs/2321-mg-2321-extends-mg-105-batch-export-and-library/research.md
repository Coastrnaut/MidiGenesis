# Research: MG-2321

## Decision 1: meaning of "take index"
- Decision: the 0-based position of the item in the queued batch.
- Rationale: the source draw fixture names each take by its position and its origin (brief, seed); a seed offset would
  change the music and break "origin identical".
- Alternatives: seed + index per take (rejected).

## Decision 2: where the origin is kept
- Decision: in the outcome (fields) and as library tags `take:<i>` and `origin:<name>`.
- Rationale: tags are searchable today and need no schema change; commas are forbidden in tags, so they become `_`.
- Alternatives: new columns (rejected: schema version change for a small addition).

## Decision 3: proving "origin identical"
- Decision: the test exports each take again alone through `exportBundle` with the same options and compares the
  SHA-256 of `full_composition.mid`.
