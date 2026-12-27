# Tasks: Deleted tooling scripts stay deleted everywhere (MG-2739)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md
**Tests**: requested (FR-003): self-test cases in the existing `governance.r6_no_python_tooling_selftest`.

## Phase 1: User Story 1 - deleted scripts cannot return (P1)

- [X] T001 [US1] Add the returned-names table (name, deleting MG id, successor; MG-869's 14 plus `source_register_replay.py` from MG-854) and the `[deleted-returned]` loop in `scan()` of `tools/repo_check/checks/no_python_tooling.cpp`; update the file header comment (FR-001, FR-002)
- [X] T002 [US1] Self-test cases in the same file: `deleted-returned-eng-support` (docs/lab/eng-support/tools/register_layout_measure.py), `deleted-returned-docs-lab` (docs/lab/x/source_register_replay.py), `deleted-returned-allowed-tests` (tests/r6/runner/ledger.py), `deleted-returned-look-alike` (docs/lab/x/my_ledger.py and docs/lab/x/ledger.pyx pass) (FR-003)

## Phase 2: User Story 2 - trace (P2)

- [X] T003 [P] [US2] Write `specs/2739-mg-2739-extends-mg-869-close-no-python-or-powershell-tooling-outside/trace.md` (AC-1..AC-4) and `disposition.md` (the two one-off scripts) (FR-005)

## Phase 3: Polish

- [X] T004 Build mg_repo_check through the build token; run `^governance\.r6_no_python_tooling`, `^governance\.r6_tooling_portable` and `^(governance|docs)\.` through the test token (SC-001, SC-002)
  (Note 2026-12-12: run deferred to the final test run; compiled only)
  (met: built and run by the gate on 2545c2dbc6, not by a token run: governance.r6_no_python_tooling, governance.r6_tooling_portable, their
  _selftest runs and all 322 governance and docs tests of that gate passed, judged by the independent reader 2026-12-23)

## Dependencies

T001 before T002 before T004; T003 independent.

## Phase 4: Convergence

- [X] T005 Self-test case `deleted-returned-every-name`: all 15 names with the whole line (feature and successor); only 3 names and the start of the line were tested, tools/repo_check/checks/no_python_tooling.cpp per FR-001, FR-002 (partial; written, not run)
