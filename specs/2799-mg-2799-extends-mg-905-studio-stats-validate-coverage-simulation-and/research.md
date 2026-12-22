# Research: MG-2799

- Decision: static trace by quoted ids. Rationale: entries log every statistics call as {function, method} with these
  ids (e.g. tools/evidence/entries/e04.cpp, e35.cpp). Alternatives: run each entry on fixtures (rejected: slow, not every
  entry has fixtures, and runs need inputs of record).
- Decision: exact-name coverage, no aliases. Rationale: a false "covered" could allow early retirement. Alternative: an
  alias table (rejected for now: no recorded decision that permutation_test equals permutation_test_exact).
- Decision: a new check, not an extension of stats-oracle-coverage. Rationale: MG-1083e is gated; its record is only read.
- Decision: pass, not fail, while gaps are open and stats.py is kept. Rationale: CLAUDE.md keeps stats.py as the oracle
  until coverage is complete; the gaps are listed, not hidden.
- Measured 2026-12-21: 28 of 62 entry files name a validated id; uncovered kendall_tau_b (E11), permutation_test (E03,
  E39, E43), tost (E02, E17); stats_oracle_coverage.tsv 23 of 64 covered. No unresolved clarification.
- Assumption (limit of the static trace): a method id that an entry builds at run time, rather than writing it as a
  quoted string, is not seen. No entry does this today (every StatsLog call names its id literally); a future one would
  show as a missing row only once it names the id.
