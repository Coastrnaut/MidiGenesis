# Research: MG-1458
- Decision: pure check plus a thin service view. Rationale: fixtures can be planted without a store; the service only gathers stored data. Alternative: compute inside `load` (would change the job view of every caller).
- Decision: match notes by stable id first. Rationale: variants of one base keep ids for untouched notes (MG-1072 distinctness uses the same ids). Alternative: onset-only matching (misses re-voiced notes).
- Decision: range values parsed only in the plain "<Track> <low>-<high>" form. Rationale: never guess from free text. Alternative: a parser for every phrasing (unbounded).
