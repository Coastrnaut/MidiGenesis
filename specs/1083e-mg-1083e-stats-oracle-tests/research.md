# Research: MG-1083e

## R1 Are any slice-e assertion groups convertible?
- Decision: no. Every test file imports scripts/experiments/stats.py in-process (`import stats as S`), and test_effects,
  test_multiplicity, test_null_wording, test_power also import freeze.py / plant.py or run evidence.py, freeze.py and
  stats.py as subprocesses. Every assertion's subject is retained Python (stats.py: exception stats-oracle; freeze.py,
  evidence.py, the runner: pending MG-1084) or a test-side independent reference that exists to check stats.py.
- Rationale: lead rule T4 (2026-12-07) keeps tests that import retained Python in-process, naming the stats parity
  oracle tests; CLAUDE.md keeps stats.py until governance.r6_stats_parity covers every method.
- Alternatives: (a) retarget the tests to the C++ `studio stats` commands with the same references: rejected, it would
  drop stats.py's own tests while it remains the parity oracle, and governance.r6_stats_parity_native already compares
  the product with an independent native oracle; (b) split the subprocess groups into C++ harnesses: rejected, the
  subjects (freeze.py, evidence.py) retire under MG-1084 and splitting leaves two harnesses for one retiring module.

## R2 How is coverage measured?
- Decision: a committed TSV maps each stats.py top-level function the tests call (`S.`/`stats.` followed by `(`) to a
  parity method name from cases.json or `-`; the check extracts both sides from the sources each run.
- Rationale: names differ between stats.py and the native oracle (wilson vs wilson_ci), so the mapping is a reviewed
  record; the check catches drift in either direction.
- Alternatives: infer by name similarity (rejected: silent false coverage).

## R3 Function universe
- Decision: names defined by `def <name>(` at column 0 of stats.py; calls of other attributes (S.py etc.) are ignored.
