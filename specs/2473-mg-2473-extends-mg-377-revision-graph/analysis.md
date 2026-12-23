# Analysis: MG-2473 (speckit-analyze, 2026-12-22)

0 CRITICAL, 0 HIGH, 1 MEDIUM, 1 LOW. Coverage 100% (FR-001..FR-006 by T003..T008; SC-003 by the regression regex).
No constitution conflicts.

| ID | Severity | Finding | Remediation (applied) |
|----|----------|---------|-----------------------|
| U1 | MEDIUM | US2 said "a song with 3 versions" while the comp needs take branches; node counts were ambiguous | US2 AC-1 names main (3 versions) plus take branches and the comp onto main |
| U2 | LOW | T006 named a "score hash" field that is not the stored-blob key | T006 uses RevisionRecord::envelopeHash (store.h:64) with a uniqueness fallback |
