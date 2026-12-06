# Research: MG-866

## R1 Process starts
- Decision: batch R6-277 job protocol for git and product program output.
- Rationale: `mg_repo_check` starts no process (MG-836); the job driver is the accepted CMake path (R6-277, R6-291).
- Alternatives: a dedicated `cmake -P` driver per check (more CMake, duplicated protocol) - rejected.

## R2 Stored critique subset
- Decision: keep Python, move to `tests/r6/corpus/critique_stored/`.
- Rationale: R6-220 single reader of recorded LLM data is `scripts/experiments/corpus.py`; the test proves selection through it.
- Alternatives: C++ port (second reader) - rejected; allowlist the old folder permanently - rejected (folder must hold no .py).

## R3 Python random reproduction
- Decision: header-only port of CPython `random.Random` for integer seeds.
- Rationale: the committed sidecars are the output of `random.Random(20261203)`; `std::mt19937`'s seeding differs.
- Alternatives: commit the drawn values as data (loses the redraw check) - rejected.

## R4 Holdout parity
- Decision: planted roots only; the current-tree case runs with an absent holdout root on both sides.
- Rationale: the holdout stays unseen until R6-235; the gate runs the real comparison.

## R5 Known-answer derivation
- Decision: subcommand `known-answers`; its `--check` of the two committed fixtures runs inside the check's selfTest.
- Rationale: no new CTest name (name list must not change), yet the port is exercised on every Release run.
