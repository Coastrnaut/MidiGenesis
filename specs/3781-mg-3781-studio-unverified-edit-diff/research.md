# Research: MG-3781

## R1. Where the difference comes from
- Decision: the `VerbCheck` of the applied reply (MG-3589).
- Rationale: it is what the person accepted; the candidate flow writes exactly its result.
- Alternatives: diffing the two stored versions again (a second source for the same numbers); the test does this
  comparison instead.

## R2. How a later change is seen
- Decision: compare the branch head token with the token right after Apply, in `refreshSong()`; the studio shell calls it
  when a song version is published.
- Alternatives: a timer (rejected: polling).

## R3. Unverified rule
- Decision: `unmet` or `notChecked` is not empty. Today every sentence-driven edit has the "musical intent" clause there,
  so the difference is kept for each of them; an edit without open clauses shows none.
