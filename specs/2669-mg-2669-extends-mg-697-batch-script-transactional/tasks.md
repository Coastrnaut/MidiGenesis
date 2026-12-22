# Tasks: MG-2669 Replay on the pinned build

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/replay-pin.md
**Tests**: requested (`backlog.mg2669.ac01_pinned_build_replay`; planted fault: the flag ignored).

## Phase 1: Setup

- [ ] T001 Confirm the MG-697 proofs of the transaction rule in tests/cli/studio/script/studio_script_core_check.cpp (A1 one version, A2/A3 head and version count unchanged) and of per-line comparison (replay identical)

## Phase 2: Foundational

- [ ] T002 Map `studio.replay.build` to the refused exit class beside `studio.replay.start` in both lists of src/cli/studio/studio_core.cpp

## Phase 3: User Story 1 - insist on the recording build (P1)

- [ ] T003 [US1] In cmdReplay (src/cli/studio/studio_script.cpp), right after the transcript is parsed and its header checked: when `require_build` is true and `header["build"] != thisBuild().toJson()` (absent counts as different) fail `studio.replay.build` with "the transcript was recorded by another build (recorded compiler X, this build Y); nothing was replayed"
- [ ] T004 [US1] Replay catalog: boolean param `require_build` and an example in src/cli/studio/studio_script.cpp
- [ ] T005 [US1] Mode `pinned` in tests/cli/studio/script/studio_script_core_check.cpp: (a) same-build replay with and without `--require-build` give equal results, build_match true; (b) transcript with the header `build.compiler` altered: with the flag exit 7, code studio.replay.build, version count and head of main unchanged, no new branch; (c) without the flag the MG-697 result (build_match false, a warning); register `backlog.mg2669.ac01_pinned_build_replay` in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - transaction rule (P1)

- [ ] T006 [US2] In the same mode: a passing atomic script adds exactly one version and moves the head; a script with a failing third line leaves head and version count unchanged

## Phase 5: Polish

- [ ] T007 Docs: `--require-build` and `studio.replay.build` in docs/cli/README.md (replay row)
- [ ] T008 Regenerate the studio catalogs (command-catalog.md, cli-reference.md); core-step dropped row if the core filter drops the new test
- [ ] T009 Build and run the targeted tests (quickstart.md); planted fault (check removed) fails (b)

## Dependencies

T001 -> T002 -> T003/T004 -> T005/T006 -> T007-T009.

## Implementation strategy

One pass: T002-T006, then polish.
