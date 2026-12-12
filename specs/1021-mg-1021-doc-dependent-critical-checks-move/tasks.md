# Tasks: Doc-dependent critical checks to typed data, IA catalogue (MG-1021)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/assertion-map.md
**Tests**: requested by the spec (FR-004 planted cases); run through the token wrappers only.

## Phase 1: Setup

- [X] T001 Confirm the Round 4 range from typed data equals the plan headings today (MG-582..MG-611, 30 ids) and record it in specs/1021-mg-1021-doc-dependent-critical-checks-move/research.md

## Phase 2: Foundational

- [X] T002 Replace `planFeatures` with a ledger reader (`.autonomy/ledger.json`, read only; ids `MG-n` with round4.baseline_count < n <= round5.baseline_count; `DEFECT input ledger: <reason>` for unreadable, not JSON, no `features` list or missing counts) in tools/repo_check/checks/ia_catalogue.cpp

## Phase 3: User Story 1 - field reason (P1)

**Independent test**: planted `feature` case fails with the field reason.

- [X] T003 [US1] Change the feature defect to `DEFECT feature <id>: moved_by '<v>' is not a Round 4 feature recorded in .autonomy/ledger.json` in tools/repo_check/checks/ia_catalogue.cpp
- [X] T004 [US1] Plant a ledger fixture (data-model.md: round4 595, round5 600, features MG-406, MG-596, MG-597) instead of the plan fixture; `feature` expects the full field reason; `feature_round3` keeps failing; new case `ledger_missing` expects `DEFECT input ledger` in tools/repo_check/checks/ia_catalogue.cpp

## Phase 4: User Story 2 - editorial changes pass (P1)

**Independent test**: three editorial planted cases exit 0.

- [X] T005 [US2] Add planted cases `editorial_plan_reworded` (plan without `#### MG-NNN` headings), `editorial_plan_absent` (no plan file) and `editorial_view_renamed` (docs view stored under another name), each expecting exit 0 and `0 orphans, 0 defects`, in tools/repo_check/checks/ia_catalogue.cpp
- [X] T006 [US2] Stop the critical run from opening the Round 4 plan and the docs view (no `stale_md` without `--docs-view`) in tools/repo_check/checks/ia_catalogue.cpp

## Phase 5: User Story 3 - docs view separate (P2)

**Independent test**: `stale_markdown` fails under `--docs-view`; docs.ia_catalogue_view passes on the tree.

- [X] T007 [US3] Add the `--docs-view` option (stale_md rule; `--write-md` re-renders) and pass it in the `stale_markdown` planted case in tools/repo_check/checks/ia_catalogue.cpp
- [X] T008 [US3] Register `docs.ia_catalogue_view` (`ia-catalogue --docs-view`, same pass regex) in tests/repo_check/batches/r6-268.cmake and add the test name to the ia-catalogue record's `tests` list in tests/repo_check/parity/r6-268.json (cases unchanged: historical port evidence)

## Phase 6: Polish

- [X] T009 Update the dispositions rows of governance.ia_catalogue and governance.ia_catalogue_negative (keep; invariant and reason naming the typed ledger source and MG-1021) in tests/governance/dispositions.json
- [X] T010 Update the check's header comment and the batch comment with the assertion-map summary in tools/repo_check/checks/ia_catalogue.cpp and tests/repo_check/batches/r6-268.cmake
- [X] T011 Build mg_repo_check and run governance.ia_catalogue, governance.ia_catalogue_negative, docs.ia_catalogue_view, governance.r8_dispositions, governance.r8_dispositions_selftest and governance.r6_repo_check_batch_parity through the token wrappers; record counts in specs/1021-mg-1021-doc-dependent-critical-checks-move/tasks.md notes

## Dependencies

T001 -> T002 -> T003/T004 (US1) -> T005/T006 (US2) -> T007/T008 (US3) -> T009..T011. All code tasks touch the same file,
so they run in order; T008 and T009 are [P]-able with each other in principle (different files).

## Implementation Strategy

MVP is US1 + US2 (the critical check on typed data); US3 keeps the docs view checked separately.

## Notes (implement, 2026-12-09)

- T001: ledger round4.baseline_count 581, round5.baseline_count 611 give MG-582..MG-611, equal to the 30 `#### MG-NNN`
  headings of round4-plan.md (grep at plan time).
- T011 (SC-003, analyze U1): before the change (branch binary before MG-1021) `ia catalogue: 227 items, 256 inventory ids
  covered, 0 orphans, 0 defects, 225 reachable today`; after: the same line, and the same with `--docs-view`.
- Self-test: 37 planted cases (33 defects detected, 4 passes: valid_catalogue_passes and the 3 editorial cases); the
  `feature` case asserts the full field reason (SC-001); `editorial_plan_reworded`, `editorial_plan_absent`,
  `editorial_view_renamed` pass (SC-002).
- CTest through the test token: governance.ia_catalogue, governance.ia_catalogue_negative, docs.ia_catalogue_view,
  governance.r8_dispositions, governance.r8_dispositions_selftest, governance.r6_repo_check_batch_parity: 6/6 passed
  (build/r8-test3.log).
