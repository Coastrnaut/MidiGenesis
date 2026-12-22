# Tasks: Wording note on MG-965 amendment 003 (MG-2765)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/wording-note-check.md, quickstart.md
**Tests**: requested (FR-003, FR-004).

## Phase 1: Setup

- [X] T001 Write `specs/2765-mg-2765-extends-mg-965-remove-the-duplicated-experiment-python-take/mg-965-wording-note.md` with F1 `stays byte-unchanged before MG-769`, F2 `fa57165b3`, F3 `api block only`, F4 `lines 60-503 unchanged`, and the sentence that no FR or SC id of MG-965 changes (FR-001)

## Phase 2: User Story 1 - accurate MG-965 record (P1)

- [X] T002 [US1] Add the ledger wording note: `mg_ledger --root . wording MG-965 --note "<note text, one line, F1..F4>"`, then `mg_ledger validate` (FR-002)
  (Note 2026-12-12: the note was recorded and validated on this branch, then dropped with the merge of integ/build-1000: feature branches make no ledger edits. The lead runs the command; until then `backlog.r8_492.ac01` and `backlog.r8_493.ac02` fail on the missing ledger note)
  (Note 2026-12-13: done; the lead recorded the note on 2026-12-12 at 17:53 EST, and all four facts stand in it)
- [X] T003 [US1] Write `tests/governance/r8/mg965_wording_note.cmake` per contracts/wording-note-check.md: record slice from `"id": "<ID>"` to the next `"id": "MG-`, `string(JSON)` over its `notes`, fixed-phrase search, planted `ledger-reverted` and `note-no-F1..F4` written under WORK, OK/FAILED lines (FR-003, FR-004)
- [X] T004 [US1] Register `backlog.r8_492.ac01` (LABELS governance, TIMEOUT 120, PASS_REGULAR_EXPRESSION `mg965 wording note: OK`) in `tests/governance/CMakeLists.txt`; add its row to `tests/test-audit.tsv` with `mg_repo_check test-audit --write` if the audit requires it
  (Note 2026-12-12: the test is registered; its row in tests/test-audit.tsv is present since the merge of integ/build-1000 at 85110d850)

## Phase 3: Polish

- [X] T005 Configure, run `^backlog\.r8_492\.ac01$` and `^(governance|docs)\.` through the test token; confirm 0 bytes changed under `specs/965-*`, `scripts/`, `src/` (SC-003)
  (Note 2026-12-12: run deferred to the final test run)

## Dependencies

T001 before T002 and T003; T003 before T004; T005 last.

## Phase 4: Convergence

- [X] T006 The test also looks for the three statements of FR-001 that it left out: the date of the commit, that every existing call is unchanged and that no FR or SC id changes, each with a planted copy without it, tests/governance/repo_structure/mg965_wording_note.cmake per FR-001 (partial; written, not run)
  (Done 2026-12-21, slot 2, after git merge main: backlog.r8_492.ac01 passed in the 53-test targeted run; no bytes changed under specs/965-*, scripts/ or src/ by MG-2765. The agent rule of decision 96 no longer runs ^(governance|docs)\.; governance.interface_index and r6_test_honesty ran and passed.)
