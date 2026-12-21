# Tasks: Studio CLI entry point for the bounded revision loop (MG-2720)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/auto-revise.md

## Phase 1: Setup

- [ ] T001 Add constraint fixtures `max-pitch.json` (track, bars 1-2, max_pitch bound below the realised top note), `bad-track.json` (well-formed, unknown track) and `bad-shape.json` (unknown field) under tests/r6/autonomy/cli/revise/

## Phase 2: Foundational (mg_core)

- [ ] T002 Add `std::optional<mgl::Project> best` to `ArmRecord` (not serialised by `json()`) and set it in `runArm` (initial realisation, then each accepted candidate) in include/midigenesis/orchestration/revision_arms.h and src/orchestration/revision_arms.cpp
- [ ] T003 Add `Result<LocatedConstraint> locatedConstraintFromJson(const Json&)` (fields track, from_bar, to_bar, kind, bound or lo/hi; "Unknown fields are refused"; errors `revision.constraint_json`) in the same files

## Phase 3: User Story 1 - revise from the CLI (P1)

**Independent test**: `backlog.r8_447.ac01`

- [ ] T004 [US1] Implement `cmdAutoRevise` in src/cli/studio/studio_auto.cpp: check order flags (2: `studio.usage.arm`, `studio.usage.rounds` "1..8 (default 4)", `studio.usage.seed_base`, `studio.usage.constraint`) -> files (3) -> parse (4: `studio.parse.plan`, `studio.parse.constraint` (the core's `revision.constraint_json`), `studio.parse.brief`) -> runArm (5: revision.*) -> branch `auto/revise-N` from main (draft) -> one agent-patch commit with reason `auto revise N <arm> record sha256 <hex>` -> result fields of the contract
- [ ] T005 [US1] Register the row `auto revise` (exits {0,1,2,3,4,5,7}, params and output schemas, side effect write, two catalog examples) in `addAutoCommands`, src/cli/studio/studio_auto.cpp
- [ ] T006 [US1] Write tests/r6/autonomy/cli/auto_revise.cmake MODE ac01: both arms on main-01, envelope fields, draft branch names, accepted rounds keep span hash, budget/evaluations equal across arms, main unchanged, rerun on a fresh copy identical, each refusal class leaves no `auto/revise-` branch, Qt-free host exit 7, a `--brief` run (tests/fixtures/r6/main/sidecars/main-01.targets.json) whose rounds all carry a recheck object (the arm-level `not_located` refusal is covered by the MG-682 arm test; the CLI passes the record through)
- [ ] T007 [US1] Register `backlog.r8_447.ac01` in tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - whole-group matrix (P2)

**Independent test**: `backlog.r8_447.ac02`

- [ ] T008 [US2] MODE ac02 in tests/r6/autonomy/cli/auto_revise.cmake: read `studio auto --help --json`, fail on any `auto *` entry not in the matrix and on any declared exit 8 or 10; run every command on a success path and one case per exit class it declares and can reach offline; after each call compare main's head with the head before the matrix; at the end search main's history for promote records
- [ ] T009 [US2] Register `backlog.r8_447.ac02` in tests/cli/CMakeLists.txt

## Phase 5: Polish

- [ ] T010 Regenerate tests/resources/generated/reference/interfaces/interface-index.json and check 0 defects; add test-honesty and core-step-dropped rows if the checks ask for them
- [ ] T011 Build `midigenesis_ws midigenesis_studio_core mg_core_tests mg_qt_tests mg_repo_check` and run `^backlog\.r8_447\.`, `^cli\.r6_auto_`, the revision arm tests, the cli/studio catalog tests and `^governance\.(interface_index|r6_test_honesty|r6_auto_dependency_direction)$`; `cli.r6_auto_*` and the MG-682 arm test passing unchanged prove FR-012
- [ ] T012 Plant the fault (remove the `auto revise` row) and record that ac01 fails; restore

## Dependencies

T001 -> T006; T002, T003 -> T004 -> T005 -> T006 -> T007; T005 -> T008 -> T009; all -> T010 -> T011 -> T012.

## Parallel

T001, T002/T003 are in disjoint files. MVP: Phase 3.
