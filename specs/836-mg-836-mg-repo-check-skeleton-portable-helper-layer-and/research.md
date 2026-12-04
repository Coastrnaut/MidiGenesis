# Research: MG-836 (R6-260)

## R1 Subcommand registration
- Decision: static self-registration (one registrar object per check source file) in the executable, sources picked up by a glob of `tools/repo_check/checks/*.cpp`.
- Rationale: later batches add one file each and edit no shared list; objects in an executable's own sources are always linked (no static-library dead stripping).
- Alternatives: a central table in main.cpp (every batch edits the same lines: merge conflicts); one executable per check (78 targets, slower builds).

## R2 File list
- Decision: CTest driver (`cmake -P`) runs `git ls-files -z --cached --others --exclude-standard` with `execute_process` and passes the list file; the C++ code starts no process (clarification Q2). Without a list (planted temp trees) a pruned walk mirrors `scripts/repo_files.py`.
- Alternatives: C++ walks the filesystem always (descends into ignored build trees and slots; slow and different from git); C++ calls git (starts a process, against the portable rule).

## R3 Exit-code propagation
- Decision: the driver ends with `message(FATAL_ERROR)` on a non-zero exit (CTest sees 1); output passes through for `PASS_REGULAR_EXPRESSION`. The program itself keeps 0/1/2.
- Alternatives: run the program directly from add_test (cannot write the file list first without a fixture test; CTest fixtures would serialise every check on one setup test).

## R4 Parity method
- Decision: a one-off parity driver (evidence only) recreates every planted case of the old Python harnesses, runs the old and the new implementation on each and on the current tree, and writes parity.md plus the committed JSON record with exit codes and a 16-hex sha256 digest of the sorted defect lines.
- Rationale: the record must not contain removed-model terms (the active-scope scan covers `tests/`).

## R5 Text semantics
- Decision: reproduce Python `str.splitlines()` and `PurePath.suffix` exactly; ASCII lower-casing is equivalent for ASCII terms.
- Rationale: line numbers in defect lines must match for parity.

## R6 Term list single source
- Decision: `tools/repo_check/data/removed-model-terms.txt` (one term per line), read by `active-scope`, `scripts/docs_check.py` and `tests/scripts/test_docs_check.py`.
- Alternatives: keep the list in the deleted Python file (impossible); duplicate it in C++ (two sources drift).
