# Tasks: Sealing guards for method minimums and varied fields (MG-1876, AC-3 and AC-4)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/design-guards.md
**Tests**: requested (governance.r6_experiment_design_guards with planted faults).

## Phase 1: Setup

- [X] T001 Write specs/1876-mg-1876-mgl-plan-and-diagnostics-researcher-guard/RESUME.md

## Phase 2: Foundational

- [ ] T002 In tools/evidence/op_experiment.cpp read and type-check design.json (`methods` [string], `planned_n` int?, `clusters` int?, `varied_fields` [string], `arms` [{id, request object}], arm ids unique and non-empty); refusal op.freeze.design naming the field; absent file = no design step

## Phase 3: User Story 1 - method minimums (P1)

- [ ] T003 [US1] In tools/evidence/op_experiment.cpp read each method's row in scripts/experiments/validated_methods.json under the freeze root; missing or not "validated" -> op.freeze.method_not_validated; `min_clusters` vs `clusters`, `min_n` vs `planned_n`, below or not stated -> op.freeze.method_minimum naming method, planned and minimum; verdicts meets | no_validated_minimum

## Phase 4: User Story 2 - arms and credentials (P1)

- [ ] T004 [US2] In tools/evidence/op_experiment.cpp refuse credential-named fields (api_key, apikey, token, password, secret, authorization; case-insensitive; any depth) with op.freeze.credential naming arm and path only; compare every arm pair by dotted object path (arrays whole, a varied path covers its subtree): op.freeze.unregistered_difference (path, both ids), op.freeze.identical_arms (both ids)
- [ ] T005 [US2] Lock adds design_sha256, methods (verdicts) and arms (id, request_sha256 of the canonical compact request JSON) only when design.json exists, in tools/evidence/op_experiment.cpp
- [ ] T006 [US2] tools/evidence/run_prereg.cpp compares design_sha256 when the lock records it (freeze_mismatch: design.json)

## Phase 5: Tests

- [ ] T007 tests/r6/operator/scaffold/experiment_design_guards.cmake registered as governance.r6_experiment_design_guards in tests/r6/operator/client/client.cmake: planted ill-typed design, unknown method, 8 clusters below 12, clusters not stated, unregistered difference, identical arms, credential field each refused with its code and no lock; a good design seals with verdicts (cluster_bootstrap_ci meets, wilson_ci no_validated_minimum) and arm hashes; no-design experiment lock has none of the new keys; post-seal design edit refused by the runner

## Phase 6: Polish

- [ ] T008 Build mg_evidence; run `^governance\.r6_experiment_(design_guards|scaffold|script_lint)$` and the test-honesty check; record specs/1876-mg-1876-mgl-plan-and-diagnostics-researcher-guard/evidence/run.md; remove RESUME.md

## Dependencies

T001, T002 first; T003 and T004 after T002 (same file, in order); T005 after T003-T004; T006 independent [P]; T007 after T005-T006; T008 last.

## Parallel and strategy

- T006 (runner) can run beside T003-T005 (different file).
- MVP: US1 (T002-T003) seals or refuses on method minimums alone; US2 (T004-T005) adds the arm checks; both are P1 and
  ship together behind one test (T007).
- Independent tests: US1 = the 8/12-cluster and no-minimum designs; US2 = the varied, unregistered, identical and
  credential designs.
