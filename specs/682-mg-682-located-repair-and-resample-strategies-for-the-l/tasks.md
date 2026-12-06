# Tasks: Located repair and resample strategies for the loop (MG-682)

**Input**: spec.md, plan.md, data-model.md, contracts/revision-arms.md, research.md, quickstart.md
**Tests**: requested (test-first): `core.r6_revision_arms`.

## Phase 1: Setup

- [X] T001 Register `core.r6_revision_arms` in tests/core/CMakeLists.txt: program `r6_revision_arms_check` from tests/r6/revision/revision_arms_check.cpp, linked to mg_core, argument the repository root, `PASS_REGULAR_EXPRESSION "r6_revision_arms_check: OK"`, TIMEOUT 600; src/orchestration sources are globbed (re-configure only)

## Phase 2: Foundational

- [X] T002 Declare the API in include/midigenesis/orchestration/revision_arms.h: `LocatedConstraint` (track; fromBar..toBar with 1 <= from <= to; kind max_pitch | min_pitch | note_count; bound 0..127; lo..hi with 0 <= lo <= hi), `constraintDistance`, `ArmOptions` (rounds 1..8, seedBase 1000, stopOnSatisfied false, optional brief, test-only candidateHook), `validateArmOptions`, `ArmRound`, `ArmRecord` (`json()`, schema `midigenesis.r6.revision_arm.v1`), `spanHash`, `runArm`, `compareArms`

## Phase 3: User Story 1 - both arms at the same budget (P1)

**Independent test**: `ctest --preset agent-ninja-release -R "^core\.r6_revision_arms$"`.

- [X] T003 [US1] Write tests/r6/revision/revision_arms_check.cpp first: scripted cases from tests/fixtures/r6/main/songs (the first up to 3 songs with a pitched ENGINE track and section whose highest or lowest note moves with the seed; max_pitch or min_pitch bound = the best extreme of the round seeds 1001..1008; at least 2 cases) fail at round 0; both arms with rounds 8 record 8 rounds and 8 evaluations; two runs give identical JSON; rounds 0 and 9 are refused; stopOnSatisfied reports unused rounds; compareArms refuses different budgets (`revision.budget_mismatch`) and cases (`revision.case_mismatch`)
- [X] T004 [US1] Implement constraint distance, options validation, the resample arm, the located-repair arm (regenerate_phrase with seed base + round, dry-run refusal `not_located:<code>`), greedy acceptance and the record JSON in src/orchestration/revision_arms.cpp

## Phase 4: User Story 2 - located repair stays in its span (P1)

- [X] T005 [US2] Extend the test: every located-repair round has hash_before == hash_after; a test-only candidateHook that moves one note of another track makes every round refused `span_leak` and the best unchanged
- [X] T006 [US2] Implement spanHash (sha256 over every note of other tracks and of the track outside [barStart(from), barStart(to+1)), all note fields, sorted) and the span-leak refusal in src/orchestration/revision_arms.cpp

## Phase 5: User Story 3 - the brief re-check gate (P2)

- [X] T007 [US3] Extend the test: with the sidecar brief (tests/fixtures/r6/main/sidecars/main-NN.targets.json) every accepted round has a re-check with no broken field; a candidateHook that moves the tempo 30 BPM away from the brief (tempo broken) is refused `recheck_broken`
- [X] T008 [US3] Implement the MG-674 re-check (recheckBriefConstraints against the initial realisation) inside each round in src/orchestration/revision_arms.cpp

## Phase 6: Polish

- [X] T009 Test-count check `ctest --preset agent-ninja-release -N -R "^core\.r6_revision_arms$"` gives 1; run governance and docs tests
- [X] T010 Evidence under .autonomy/evidence/MG-682/ (command, exit code, log sha256, revision); checklists 0 unchecked; full Release ctest at the group end

## Dependencies

T001-T002 first; US1 before US2 and US3 (both extend the arm loop); Polish last.

## Parallel examples

None inside the feature (one source file, one test file).

## Implementation strategy

MVP = US1; US2 and US3 add the two refusal checks to the same round loop.

## Converge (2026-12-06)

Assessed the code against spec, plan and tasks after the group merge of main: no unbuilt requirement remains; no task appended. Full Release ctest at the merged revision 1435/1439 (failures not from this group: research.r6_e15 fails on main; test_local_detect and test_campaign pass alone; governance.r6_pin_manifest fixed by the MG-734 pins rule, governance and docs 216/216 after). Evidence: .autonomy/evidence/<id>/agent-slot4/.
