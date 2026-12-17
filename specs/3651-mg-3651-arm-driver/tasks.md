# Tasks: Arm driver for experiment arms (MG-3651)

**Input**: spec.md, plan.md, data-model.md, contracts/arm.md, quickstart.md

## Phase 1: Setup

- [ ] T001 Add `arm.py` to the experiment package file list in src/CMakeLists.txt (`_experiment_files`)
- [ ] T002 Forward a first argument `arm` from `main` in scripts/experiments/review/experiment.py to `arm.main`

## Phase 2: Foundational

- [ ] T003 Write the declaration check and the pin (`mg.experiment.arm/1`, label = fingerprint of identity, `arm.mixed`, `arm.declaration`, `arm.workspace`; item ids "letters, digits, `_`, `-`, 1..40"; `max_wait` "0..86400"; `cap` ">= 1") in scripts/experiments/review/arm.py

## Phase 3: User Story 1 - run a declared arm (P1)

- [ ] T004 [US1] Item loop in scripts/experiments/review/arm.py: plan = template + overrides, `experiment.run` in `items/<id>/run-<n>`, item record written before and after (atomic) before the item's line is printed

## Phase 4: User Story 2 - arm receipt (P1)

- [ ] T005 [US2] Arm receipt (`mg.experiment.arm_receipt/1`) in scripts/experiments/review/arm.py: group item receipts by (parent_sha256, lead), `coverage.merge` per group, declared-lane accounting, status, summary; `--status`

## Phase 5: User Story 3 - never pool (P1)

- [ ] T006 [US3] `arm merge A B --out` in scripts/experiments/review/arm.py: same label only, prefixed items, recomputed receipt

## Phase 6: User Story 4 - resume, QUIET, pressure, cap, rerun (P2)

- [ ] T007 [US4] Before each item: `capacity_block`/`wait_for_capacity` (QUIET stops at once, pressure waits up to max_wait), cap per invocation, resume of started items, `--rerun ITEM` new attempt in scripts/experiments/review/arm.py

## Phase 7: Tests and polish

- [ ] T008 Test scripts/experiments/review/tests/arm_test.py on tests/fixtures/chart/funk-002.mgchart: two-item arm with cap 1, resume, planted started item, rerun, `arm.mixed` (run and merge), QUIET, invalid declaration
- [ ] T009 Register CTest `core.experiment_arm` in tests/cli/CMakeLists.txt beside `core.experiment_coverage`
- [ ] T010 Document `midigenesis experiment arm` in docs/cli/README.md (one short section)
- [ ] T011 Build Release and run `ctest -R "^core\.(experiment_arm|experiment_coverage|experiment_contract|experiment_entry_points)$"` through the test token; record the result here

## Dependencies

T001-T003 before US phases; US1 before US2-US4; T008-T011 last. All in one file except T001, T002, T009, T010 (those are [P]-able but tiny).
- [ ] T012 Call settings in the identity (model, effort, output_ceiling, wall_limit_s), validated, recorded per attempt as `call`, mixed refused, in scripts/experiments/review/arm.py and tests/arm_test.py (FR-014, owner decision 200 parity)
