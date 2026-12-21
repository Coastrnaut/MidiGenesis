# Research: MG-2799

- Decision: static trace by quoted ids. Rationale: entries log calls with these ids (StatsLog {function, method}); a
  run would need inputs of record. Alternative: run each entry on fixtures (rejected: slow, and not every entry has one).
- Decision: exact-name coverage, no aliases. Rationale: conservative; a false "covered" could allow early retirement.
- Measured 2026-12-21: 28 of 62 entry files name a validated id; uncovered ids kendall_tau_b (E11), permutation_test
  (E03, E39, E43), tost (E02, E17); stats_oracle_coverage.tsv 23 of 64 covered.
