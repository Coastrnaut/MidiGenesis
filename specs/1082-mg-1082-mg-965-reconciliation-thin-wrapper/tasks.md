# Tasks: MG-965 reconciliation and thin wrapper replacement

**Input**: specs/1082-mg-1082-mg-965-reconciliation-thin-wrapper/ (spec, plan, research, data-model, contracts/python-census.md, quickstart)
**Tests**: requested (FR-008, SC-002): planted self-test cases in the same check, plus the real-tree run.

## Phase 1: Setup

- [ ] T001 Create tests/repo_check/batches/r8-g18.cmake registering `governance.r8_python_census` (CHECK python-census, PASS_REGULAR_EXPRESSION "python census: OK") and `governance.r8_python_census_selftest` (ARGS --self-test, PASS_REGULAR_EXPRESSION "python-census self-test: OK")

## Phase 2: Foundational

- [ ] T002 Skeleton of tools/repo_check/checks/python_census.cpp: options --census/--reconciliation/--retained (defaults of contracts/python-census.md), tracked Python list from `listFiles` filtered to `.py`/`.pyw` any case, TSV reader skipping `#` and the header, exit 2 with `ERROR` on an unreadable input (FR-004 last sentence), `MG_REPO_CHECK(python_census, "python-census", ...)`
- [ ] T003 LF-normalised sha256 and byte size helper (CRLF -> LF before hashing, research R3) and the consumer scan (research R2: tracked files outside `specs/`, `.autonomy/`, `docs/lab/` and the three data files, whole-word `import M`, `from M import`, `M.py`) in tools/repo_check/checks/python_census.cpp

## Phase 3: User Story 1 - MG-965 reconciliation record (P1)

**Independent test**: the record matches the recomputed state; a planted missing consumer is `reconciliation-drift`.

- [ ] T004 [US1] Reconciliation check in tools/repo_check/checks/python_census.cpp: all five of T007, T008, T009, T013, T018 required (`reconciliation-missing`), recomputed actual/bytes/sha256/consumers equal the row (`reconciliation-drift <task>`), columns `task	file	tasks_state	actual	bytes	sha256	consumers	decision	successor` (data-model)
- [ ] T005 [US1] Write tests/governance/r8/mg965_reconciliation.tsv from the tree (T007 smf.py, T008 validity.py, T009 freeze.py, T013 `-`, T018 studio.py;run_experiment.py) with decisions "amendment 001/002/003 (owner option A)" and successors (MG-1083/MG-1084/MG-1085)
- [ ] T006 [US1] Planted cases: missing consumer, wrong sha256, missing task row

## Phase 4: User Story 2 - Per-script census (P1)

**Independent test**: real tree passes; planted unknown, stale, unclassified, pending-without-successor, unapproved-exception, empty-reason and duplicate each fail.

- [ ] T007 [US2] Census rules in tools/repo_check/checks/python_census.cpp: class one of `native|exception|pending|historical`; exception successor in {speckit, daw-host, stats-oracle, theory-reference, citations}; pending successor matches `MG-[0-9]+`; native successor non-empty; reason non-empty; unique path; every tracked Python file has a row (`unknown`), every row a tracked file (`stale`); `CLASS` count lines and the OK/FAIL summary line
- [ ] T008 [US2] Write tests/governance/r8/python_census.tsv: one row per tracked Python file, classes from clarification 5 and the consumers (scripts/experiments and tests Python pending with MG-1083/MG-1084/MG-1085; stats.py stats-oracle; theory_reference/ theory-reference; citations.py citations; .specify speckit; tools/daw daw-host; docs/lab one-off tools historical unless a CMake file or test runs them)
- [ ] T009 [US2] Planted cases for each census defect kind (7) and a clean planted tree that passes

## Phase 5: User Story 3 - Retention list follows the census (P2)

- [ ] T010 [US3] Append `[census: pending MG-NNNN]` to each whole-file residual reason in tests/governance/r7/thin_wrappers_retained.txt (glob rows included); keep `governance.r7_thin_wrappers` passing
- [ ] T011 [US3] Retention cross-check of whole-file rows only (empty region; region rows such as the evidence.py kept region are out of scope) in tools/repo_check/checks/python_census.cpp (`retention-untagged`, `retained-but-not-pending`, `retention-mismatch`) with planted cases

## Phase 6: User Story 4 - Paper v1 statistics path (P2)

- [ ] T012 [US4] One-off comparison by hand: run the 9 functions of docs/lab/paper/exp/stats.py (read-only, `python -I`) and the matching `studio stats` methods on fixed hand inputs; record function, active (no), native counterpart, inputs, values and outcome, plus one planted wrong value reported as a difference, in specs/1082-mg-1082-mg-965-reconciliation-thin-wrapper/evidence/paper-v1-comparison.md; Paper v1 files unchanged

## Phase 7: Polish

- [ ] T013 Build through the token; record the measured run time of `governance.r8_python_census` (SC-006, under 5 s); targeted tests `^(governance\.r8_python_census|governance\.r7_thin_wrappers)` and `^(governance|docs)\.`; record results and the census class counts in quickstart.md notes; confirm 0 bytes changed in specs/965-*, registration/deviation files and docs/lab/paper (SC-005)

## Dependencies

T001-T003 before US1-US3. US1 and US2 share the check file: sequential. US3 after US2. US4 independent [P]. T013 last.

## Parallel examples

T012 alongside T004-T011 (different files).

## Implementation strategy

MVP: US1 + US2 (true MG-965 state and a census that blocks unknown Python). Then US3 and US4.
