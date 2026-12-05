# Research: MG-854 (R6-278)

## R1 Where the git merge cases run
- Decision: a `cmake -P` driver (tests/repo_check/r6-278/merge_driver.cmake) creates the temporary repositories with
  `execute_process(git ...)`, merges, and runs `mg_repo_check source-register --markdown` on the result.
- Rationale: mg_repo_check starts no process (MG-836 rule); CMake script mode is the portable runner (owner rule).
- Alternatives: C++ process start (refused by the framework rule); dropping the cases (weakens union-merge detection).

## R2 One test name, two behaviours (governance.research_register)
- Decision: `research-register --self-test` runs the live check first, then the planted cases.
- Rationale: the old test was the harness, whose first case ran the check on the live register.

## R3 Last Round 6 id
- Decision: read id-map.json `amendments` spans in C++ (827 + distinct ids), mirroring ledger.round6_planned_last().
- Alternatives: hard-code the number (breaks at the next amendment).

## R4 Unicode title folding
- Decision: a small table-based fold (plan A1); parity on the live register verifies.
- Alternatives: ICU (a new dependency, refused), ASCII only (would differ on the live ö title only in key spelling but
  could miss Latin-1 case pairs).

## R5 Replay script
- Decision: retire scripts/source_register_replay.py with the validator (plan A3).
- Alternatives: rewrite it to call the C++ program (needs a binary path for a no-caller one-off).
