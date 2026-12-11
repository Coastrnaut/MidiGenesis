# Research: MG-1083d

## R1 planted.py: delete, not convert
- Decision: delete after a caller proof (git grep of the path and of `import planted`/`from planted`).
- Rationale: MG-840 ported it to tests/r6/process/planted.cmake ("equal to the former Python helper"); MG-873 retired
  scripts/premerge_check.py, its last user. It holds no assertion, so there is nothing to map.
- Alternatives: convert to C++ (no caller; duplicate of planted.cmake) - rejected.

## R2 Fixture analyses: pending MG-1085
- Decision: census `pending MG-1085`, map rows removed.
- Rationale: the retained runner (scripts/experiments/run_experiment.py, live) loads them as Python plug-ins inside the
  planted pipeline roots (tests/r6/hb/hb_pipeline_root.h; tests/r6/experiments.cmake says they "stay Python run by the
  runner"). They leave Python with the per-entry analyses (MG-1085, R8F31-C), as MG-1083b decided for the runner
  fixtures.
- Alternatives: keep in family D under MG-1083c - rejected (C does not own the runner's plug-in format).

## R3 Allowance removal
- Decision: drop the path from the MG-869c Temporary list.
- Rationale: a temporary entry with no file prints "RESOLVED ... remove this temporary entry"; removing it keeps the
  report clean. The two other files in that list stay.
