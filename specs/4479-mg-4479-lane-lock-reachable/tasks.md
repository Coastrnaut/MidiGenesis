# Tasks: A lane can be locked by its name or id

**Input**: Design documents from `specs/4479-mg-4479-lane-lock-reachable/` (spec, plan, research, data-model, contracts/lock-track-ref.md, quickstart)

**Tests**: requested by the spec (FR-009): a user-path test through the real program and two plants.

**Rule**: no build or test before the lead names a slot. A box is ticked only from a named log under
`C:/GIT/MidiGenesis-tmp/spec-handover/mg-4479/`.

## Phase 1: Setup

- [ ] T001 Merge MG-4870's branch (feat/mg-4868-4870-files-true, or main once it has joined) into feat/mg-4479-4635-lock-ref-write-order when the lead says so; confirm `idList(const char* option, const std::string& text)` and `readWhole` exist in src/cli/studio/studio_edit.cpp; log `mg-4479/merge.log`
- [ ] T002 Reconfigure the slot the lead names (`cmake --preset windows-msvc-ninja` through msvc_env) and build `midigenesis_ws` and `mg_qt_tests` only (`--target`), through the build token at -j 5; log `mg-4479/build-base.log`

## Phase 2: Foundational

- [ ] T003 Write the test script tests/cli/studio/edit/lock_by_name.cmake: makes a song with tracks of ids 1 Drums, 2 Bass, 3 "2nd Guitar" (and a second song with two tracks "Horn" of ids 31 and 32 and a track "808" of id 5) through `midigenesis_ws`, a `ws()` helper that keeps exit code, stdout and stderr, and a `-DSTAGE=1|2` switch; ends with `lock_by_name: OK`
- [ ] T004 Register `cli.studio_lock_by_name_mg4479` in tests/cli/CMakeLists.txt (`-DWS=$<TARGET_FILE:midigenesis_ws>`, PASS_REGULAR_EXPRESSION "lock_by_name: OK", TIMEOUT 300, the Qt PATH environment as in the MG-4112 tests)

## Phase 3: User Story 1 - text after a number is never read as the number (P1) 🎯 MVP

**Goal**: `2nd Guitar`, `2x`, `-1` are refused on `--track`, `--tracks`, `--notes`; digits-only answers are unchanged.
**Independent test**: `ctest -R "^cli\.studio_lock_by_name_mg4479$"` with `STAGE=1`.

- [ ] T005 [US1] In lock_by_name.cmake (stage 1 cases): `--track "2nd Guitar"` exits 5, stderr/JSON names `--track` and `2nd Guitar` and "nothing was written", `studio lock list` shows no track lock, the head revision is unchanged (US1 AS1)
- [ ] T006 [US1] In lock_by_name.cmake: `--kind region --scope track --tracks "1,2x"` and `--kind note --notes "5,-1"` are refused naming their option and item (US1 AS2)
- [ ] T007 [US1] In lock_by_name.cmake: `--track 2` answer and exit code equal a stored expected answer (tests/cli/studio/edit/lock_by_name.expected.json, written from the base build at T002 before any change of this feature), and the song file's bytes after the lock equal the base build's (US1 AS3, FR-007)
- [ ] T008 [US1] Write `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4479-plant-01-leading-number.patch` (idList back to `std::stoull` on each item), apply, build, run the test: red on T005 with Bass locked; revert, green; logs `mg-4479/plant-01-red.log`, `mg-4479/plant-01-green.log`
- [ ] T009 [US1] Run the feature test and the studio edit tests (`-R "^(cli\.studio_lock_by_name_mg4479|.*r6_studio_edit|.*parity)"`) through the test token, -j 8, --timeout 900; log `mg-4479/us1-tests.log`

## Phase 4: User Story 2 - lock by name or id:N (P2)

**Goal**: `--track REF` that is not a whole id is resolved by findLane and locked through setLaneLock.
**Independent test**: the same ctest with `STAGE=2`.

- [ ] T010 [US2] In src/cli/studio/studio_edit.cpp `editLock` (kind track): keep a whole id as today; otherwise call `findLane(c, text)`; on error return `lockError(<lane sentence>)`; on success refuse "already locked/unlocked" as for an id, then `setLaneLock(c, text, add)` and answer with `laneLabel` (contract points 3-4)
- [ ] T011 [US2] In src/cli/studio/studio_edit.cpp option schema: `"track"` maxLength 32 → 256 and its description "track id, track name or id:N (kind track)" (FR-006); `--tracks` and `--notes` unchanged
- [ ] T012 [US2] In lock_by_name.cmake (stage 2 cases): `2nd Guitar` locks id 3 only and a later `studio edit apply` moving a note of track 3 exits 7 naming it (US2 AS1); `Horn` refused with ids 31 and 32 and "id:<n>", `id:32` locks only 32 (AS2); `808` refused as "no track 808", `id:5` locks the track "808" (AS3); lock twice refused, unlock by name without `--allow-lock-override` refused (AS4); an unknown name refused (AS5); a track named `id:5` found by name (edge case); each command is a new process, so the lock is read back from the saved song (FR-004 save and reopen); a `--base-revision` older than the head is refused as today (edge case)
- [ ] T013 [US2] Switch the registered test to `-DSTAGE=2` in tests/cli/CMakeLists.txt (stage 1 cases that stage 2 replaces are dropped; T006 and T007 stay)
- [ ] T014 [US2] Write `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4479-plant-02-first-match.patch` (a shared name takes the first track instead of refusing), apply, build, run: red on the `Horn` case; revert, green; logs `mg-4479/plant-02-red.log`, `mg-4479/plant-02-green.log`
- [ ] T015 [US2] Re-run plant 01 against stage 2 (red on the `2nd Guitar` case, Bass locked); logs `mg-4479/plant-01b-red.log`, `mg-4479/plant-01b-green.log`

## Phase 5: Polish and cross-cutting

- [ ] T016 Run the targeted tests after the final merge of main: the feature test, tests registered from tests/cli/studio, the CLI suite and `ctest --preset agent-ninja-product` (tests/ and CMake files changed); logs `mg-4479/targeted.log`, `mg-4479/product.log`
- [ ] T017 Name in the report the ledger note for MG-4418 ("setLaneLock wired by MG-4479") for the lead to record
- [ ] T018 Run /speckit-converge through the Skill tool; mark the new person-visible sentences of contract point 3 as owner wording in converge.md
- [ ] T019 Renew the generated command lists (docs/cli) in a separate last commit; log `mg-4479/lists.log`

## Dependencies

- T001 → T002 → T003/T004 → US1 (T005-T009) → US2 (T010-T015) → T016-T019.
- T007's expected answer is written from the base build before T010 changes any code.
- US2 depends on US1 (stage 1 must refuse first). MG-4479 is recorded only when both stages are green in one gate.

## Parallel opportunities

- T005, T006 and T007 are cases of one file and are written together; T008's patch can be written in parallel with them.
- T011 and T012 touch different files and may be written in parallel.

## Implementation strategy

MVP is US1 (refusal, plant 01). US2 follows on the same branch before the feature joins.
