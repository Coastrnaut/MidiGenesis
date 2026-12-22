# Tasks: Correct the MG-375 benefit claim in the role tool sets (MG-2220)

**Input**: Design documents from `specs/2220-mg-2220-rs-023-residual-src-orchestration-role-tools-cpp-3-still-say/`

**Tests**: requested by the acceptance (backlog.cap_0579.ac01 and its planted fault).

## Phase 1: Setup

- [ ] T001 Create the folder tests/governance/claims/ and keep RESUME.md in the spec folder while the id is in progress

## Phase 2: Foundational

- [ ] T002 Write tests/governance/claims/no_benefit_claim.cmake per contracts/claim-check.md: first line `cmake_minimum_required(VERSION 3.25)`; inputs ROOT (required) and PLANT (optional); scans ROOT/src and ROOT/include recursively, lowercases each line, reports every "measured a benefit" hit as `<relative path>:<line>`; prints `no_benefit_claim: OK <N> files` or fails with `no_benefit_claim: FAIL ...`; in PLANT mode writes `<PLANT>/src/planted.cpp` with the old sentence, scans `<PLANT>` and prints `no_benefit_claim: OK planted rejected <finding>` only when it is rejected

## Phase 3: User Story 1 - The code states only what MG-375 measured (P1)

**Independent test**: `ctest -R "^backlog\.cap_0579\."` passes 2 of 2.

- [ ] T003 [US1] Rewrite the comment at src/orchestration/roles/role_tools.cpp lines 3-4 to state the measured facts (harness validated and tool turns cost tokens; real runs recorded tool calls, Claude 520 at medium effort and Qwen 391, all windows merged; no musical quality benefit measured) and no benefit claim; touch no other line
- [ ] T004 [US1] Register backlog.cap_0579.ac01 (PASS_REGULAR_EXPRESSION `no_benefit_claim: OK [0-9]+ files`) and backlog.cap_0579.ac01_planted (PASS_REGULAR_EXPRESSION `no_benefit_claim: OK planted rejected`, WORK under the build tree) in tests/governance/CMakeLists.txt with an MG-2220 comment
- [ ] T005 [US1] Sweep docs/ outside docs/lab and README.md for the claim and record the result (0 hits expected) in research.md Decision 4

## Phase 4: User Story 2 - Nothing else changes (P2)

**Independent test**: the role tool set document check passes with the committed document unchanged.

- [ ] T006 [US2] Reconfigure (`cmake --preset windows-msvc-ninja`), then run `ctest -R "^backlog\.cap_0579\.|r6_280|role_toolset"` through the test token and record the result; confirm `git diff main -- tests/resources/generated/engineering/rounds/round4/role-toolsets.md` is empty

## Phase 5: Polish

- [ ] T007 Add rows for the two new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops them (core.gate_core_step_dropped_list), and run `mg_repo_check cmake-script-policy --root <slot>` (must print OK)
- [ ] T008 Delete RESUME.md and commit

## Dependencies

T001 → T002 → T003, T004 → T006 → T007 → T008; T005 is independent ([P] with T003).

## Implementation Strategy

MVP is User Story 1 (T001-T005); User Story 2 is a confirmation run.
