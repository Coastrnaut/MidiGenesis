# Tasks: The two-clean-builds comparison stays a manual CI job (MG-3064)

**Input**: spec.md, plan.md, research.md, contracts/repro-policy.md, quickstart.md
**Tests**: requested by the spec (FR-010: CTest `build.repro_dispatch_policy` with planted copies).

## Phase 1: Setup

- [ ] T001 Write RESUME.md in specs/3064-mg-3064-additions-mg-1012-eng/RESUME.md (done, next step, commands)

## Phase 2: Foundational

- [ ] T002 Create cmake/repro_policy.cmake: `cmake_minimum_required(VERSION 3.25)` first, -DROOT check, input reads with `repro_policy: cannot read <file>`, comment stripping, job-block extraction, the FAIL/OK printing of contracts/repro-policy.md

## Phase 3: User Story 1 - manual only (P1)

- [ ] T003 [US1] Rules job-missing, job-condition, input-default, schedule-trigger in cmake/repro_policy.cmake
- [ ] T004 [US1] Rules compare-elsewhere (rest of windows-ci and every other .github/workflows/*.yml) and compare-in-ctest (tests/**/*.cmake and CMakeLists.txt, allowed list of FR-006) in cmake/repro_policy.cmake

## Phase 4: User Story 2 - two clean builds (P1)

- [ ] T005 [US2] Rules job-cache, job-two-folders, job-steps in cmake/repro_policy.cmake

## Phase 5: User Story 3 - flags (P2)

- [ ] T006 [US3] Rules brepro-compile, brepro-link, path-flags in cmake/repro_policy.cmake

## Phase 6: Test and registration

- [ ] T007 Write tests/cmake/repro_policy_test.cmake: real tree passes with `repro_policy: OK (11 rules)`; 12 planted copies (SC-002) each fail with exactly their reason; ends `repro_dispatch_policy_test: OK`
- [ ] T008 Register build.repro_dispatch_policy in tests/build.cmake beside build.repro_manifest (PASS_REGULAR_EXPRESSION, TIMEOUT 120)
- [ ] T009 [P] Add the row `build.repro_dispatch_policy` to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted)

## Phase 7: Polish

- [ ] T010 Run the check by hand on the slot (`cmake -DROOT=. -P cmake/repro_policy.cmake`) and the test through the test token; run governance.cmake_script_policy
- [ ] T011 Confirm the diff touches no .github/workflows file and no build flag (SC-004); delete RESUME.md

## Dependencies

T002 before T003-T006; T003-T006 before T007; T008 after T007; T009 any time; T010-T011 last.
MVP: US1 (T002-T004, T007 partial).
