# Tasks: Scoped paid route as kit operations (MG-3842)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/kit-scoped-ops.md, quickstart.md
Every test runs dry_run or mock through the transport spy; no task makes a paid call.

## Phase 1: Setup

- [X] T001 Restore the reverted MG-1109 kit slices with `git revert --no-commit c28088b659` (tools/evidence/kit/ops/scoped/, registry.{h,cpp}, run/run.cpp, tools/evidence/CMakeLists.txt, tests/evidence/kit/scoped*, the workbench plan-path seam) and resolve the two conflicts per research R1
- [X] T002 Rename the operation ids to `scoped_s`, `scoped_s_nolock`, `scoped_w` in tools/evidence/kit/ops/registry.cpp, tools/evidence/kit/ops/scoped/*.cpp, tests/evidence/kit/scoped/definition.json and tests/evidence/kit/scoped.cmake (FR-001)

## Phase 2: Foundational

- [X] T003 Build `mg_evidence mg_oracle_lock` and fit the restored code to the current kit (OpContext cache folder, transport, record writer) in tools/evidence/kit/

## Phase 3: User Story 1 - stored once (P1)

- [X] T004 [US1] Store S and W once per brief before the first dispatch, S-nolock pairing, `request_differs` on changed bytes, in tools/evidence/kit/ops/scoped/store.cpp (FR-002, FR-003)
- [X] T005 [US1] Pre-send check at dispatch with the arm's pinned digest (`t_s_sha256`, `t_w_sha256` in tests/evidence/kit/scoped/pins.json, from tests/fixtures/scoped/T_S.sha256 and T_W.sha256) in tools/evidence/kit/ops/scoped/apply.cpp (FR-004)
- [X] T006 [US1] Driver modes `dryrun` and `pair` in tests/evidence/kit/scoped.cmake pass, spy `sent` 0

## Phase 4: User Story 2 - S apply (P1)

- [X] T007 [US2] S apply through the plan path with L, refusal code verbatim, one repair, in tools/evidence/kit/ops/scoped/apply.cpp (FR-005); driver modes `refusal` and `repair` pass

## Phase 5: User Story 3 - lock-free copy (P1)

- [X] T008 [US3] Copy step `kit.scoped.copy_unlocked` for S-nolock and W, never promoted, lock distance equal to mg_oracle_lock (FR-006); driver mode `nolock` passes

## Phase 6: User Story 4 - records and refusals (P2)

- [X] T009 [US4] Record fields and pre-send refusals `model_mismatch`, `effort_mismatch`, `request_too_large`, `base_plan_missing`, `scope_invalid` (FR-007, FR-008); planted records pass/fail per code (FR-009); driver mode `records` passes
- [X] T010 [US4] Safety mode: planted secret and private path absent, refused S never replaced, four planted out-of-scope operations refused with `sent` 0, no CTest reaches mg_real_run (FR-010, SC-002); driver mode `safety` passes

## Phase 7: Polish

- [X] T011 Register the seven tests in tests/evidence/CMakeLists.txt; run `evolution.scoped_request`, `evidence.r8_kit_.*`, `evidence.kit_.*` and `governance.(interface_index|r6_test_honesty)` through the test token; bench goldens unchanged (FR-011, SC-004)
- [X] T012 Write the slice layout and the T_S and T_W hashes into quickstart.md Evidence (FR-012), tick MG-1109's open tasks T001-T002 kit part, T010-T021 and T023 in specs/1109-mg-1109-scoped-paid-request-builder/tasks.md with a pointer to MG-3842 (MG-1109 is pending, not gated)

## Dependencies

T001 → T002 → T003 → US1 → US2, US3 (parallel) → US4 → Polish. Split rule: if T007/T008 do not fit, keep US1 and US4.
