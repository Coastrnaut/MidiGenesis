# Research: MG-1814 AC-1

- Decision: extend `studio bench run`. Rationale: MG-719's bench is the operator's measure tool, already offline,
  Qt-free and reporting median/p95 with warm-ups. Alternatives: a new command (duplicates host/build metadata).
- Decision: project 128 bars x 8 tracks via the bench's own syntheticMgl. Rationale: about 4 minutes at 120 qpm, a
  real song size, and deterministic. Alternatives: a fixture file (no real project may be committed; a planted file
  adds nothing).
- Decision: an edit = change one note's velocity, then write SMF bytes. Rationale: playable output after an edit is
  the SMF; velocity changes keep the note count and timing fixed. Alternatives: full re-analysis per edit (that is
  completion, not edit latency).
- Decision: percentiles nearest-rank over all measured edits (20 x iterations). Rationale: matches MG-719's p95.
- Decision: budgets 20000 / 250 / 5000 ms, stated as uncalibrated targets. Rationale: AC-1 needs a stated budget per
  number; no measured baseline exists to calibrate them, so the report says so.
- Decision: the test asserts presence, types, ordering p50<=p90<=p95<=p99, edits count and within flag consistency,
  never a time value against a budget. Rationale: brief rule "never flaky".
