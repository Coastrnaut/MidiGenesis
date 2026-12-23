# Tasks: Automatic revision starts from the song (MG-4158)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/auto-revise.md, quickstart.md
**Tests**: requested (lead: a test on the user's way for each AC with its planted fault); written before the code.

## Phase 1: Setup

- [X] T001 Add the test inputs: a constraint and an edit for main-01 in tests/r6/autonomy/cli/revise/ (start-*.json)

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/r6/autonomy/cli/auto_revise_start.cmake with helpers (import, export to mgproj, head revision, per-track notes text) and MODE ac01..ac04 skeletons, each printing `auto_revise_start_<mode>: OK`
- [X] T003 Register backlog.mg4158.ac01..ac04 in tests/cli/CMakeLists.txt next to backlog.r8_447 (needs midigenesis_ws and midigenesis_studio_core)
- [X] T004 Change tests/orchestration/revision/revision_arms_check.cpp to build the start `Project{plan, compile(plan, seed 1)}` and pass it to every runArm call; every assertion stays (FR-006)

## Phase 3: User Story 1 - a hand edit stays in the draft (P1)

**Independent test**: backlog.mg4158.ac01.

- [X] T005 [US1] ac01 in auto_revise_start.cmake: import main-01, change one note of another part with `studio edit apply`, run auto revise for both arms; the edited note (number and pitch) is in each draft and every other part's notes equal main's; the merge preview of the draft into main does not list that note; planted: the same comparison on a fresh seed 1 import must find the edit missing
- [X] T006 [US1] include/midigenesis/orchestration/revision_arms.h and src/orchestration/revision_arms.cpp: runArm(arm, caseId, const mgl::Project& start, constraint, options); best = start; initial distance and brief re-check on start.score
- [X] T007 [US1] src/orchestration/revision_arms.cpp: resample takes the whole located track from the round's new song (compiled with the start's pad and bass guard), new note numbers from the candidate, engine record from the plan; refusal `part_leak` when another part changed
- [X] T008 [US1] src/cli/studio/studio_auto.cpp cmdAutoRevise: snapshot main, start = {main plan, main score}, draft branch created from the snapshot's revision id, proposed envelope keeps plan state (attached, or detached with its reason) and constraints; output `start_revision`; schema kReviseOutput updated

## Phase 4: User Story 2 - the seed stays (P1)

**Independent test**: backlog.mg4158.ac02.

- [X] T009 [US2] ac02 in auto_revise_start.cmake: import at seed 2, one round; notes outside the located track equal the seed 2 song and differ from a seed 1 import in at least one note; initial_distance equals the distance computed on the seed 2 song (bound constraint met case: draft equals main); planted: the seed 1 import fails the same comparison

## Phase 5: User Story 3 - locks (P2)

**Independent test**: backlog.mg4158.ac03.

- [X] T010 [US3] ac03 in auto_revise_start.cmake: `studio lock add --kind region` on another part, run auto revise: exit 0, the draft has the lock, locked notes unchanged; a song setting (pad_bass_guard on) is kept in the draft; a region lock on the located part's bars: no accepted round changes a locked note; planted: the seed 1 import has no lock (the check finds it missing)
- [X] T011 [US3] src/orchestration/revision_arms.cpp: a candidate with lock violations against the start is refused `locked`

## Phase 6: User Story 4 - refusals before any work (P2)

**Independent test**: backlog.mg4158.ac04.

- [X] T012 [US4] ac04 in auto_revise_start.cmake: a song with no plan (imported MIDI), another plan, a constraint naming a missing part: each exit 5 with its code, no auto/revise- branch, main unchanged; planted: the matching plan runs (exit 0), so the refusal is the plan's doing
- [X] T013 [US4] src/orchestration/revision_arms.cpp: start checks `revision.start_mismatch` (track missing in plan or song; plan timeline differs from the song's time map)
- [X] T014 [US4] src/cli/studio/studio_auto.cpp: `studio.validation.revision_no_plan` and `studio.validation.revision_plan_mismatch` (canonical comparison) before any write

## Phase 7: Polish

- [X] T015 Regenerate tests/resources/generated/reference/cli/command-catalog.md, cli-reference.md and tests/resources/generated/reference/interface-index.json (if it changes); add a paragraph to docs/cli/README.md
- [X] T016 Build mg_core_tests midigenesis_ws midigenesis_studio_core; run `^(backlog\.mg4158\.ac0[1-4]|backlog\.r8_447\.ac0[12]|core\.r6_revision_arms|governance\.(interface_index|gate_core_step_dropped_list))$` and the touched area (tests registered from tests/orchestration and tests/r6/autonomy)

## Dependencies

T001-T004 first; US1 (T005-T008) before US2-US4, which reuse its code; T015-T016 last.

## Parallel examples

T005, T009, T010 and T012 are modes of one file (sequential); T004 and T006 touch different files [could run in parallel].

## Implementation strategy

MVP: US1 (the lost edits). US2 comes with it (same start). US3 and US4 add the lock refusal and the up-front checks.
