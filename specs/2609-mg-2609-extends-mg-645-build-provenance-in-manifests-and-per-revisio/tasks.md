---

description: "Task list for MG-2609"
---

# Tasks: Which build made this, and where does a replay first differ

**Input**: Design documents from `/specs/2609-mg-2609-extends-mg-645-build-provenance-in-manifests-and-per-revisio/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/build-and-replay.md

**Tests**: asked for by the acceptance; each has a planted fault.

**Format**: `[ID] [P?] [Story] Description`. [P] = other files, no open dependency.

## Phase 1: Setup

- [X] T001 Register the test program and the `backlog.mg_2609.*` tests in `tests/cli/studio/reports/reports.cmake`

## Phase 2: Foundational

- [X] T002 Write the Qt, Python, CMake and platform kit versions into the generated header in
  `cmake/MidiGenesisBuildProvenance.cmake`; text that is not a version becomes `unknown` (FR-001, FR-012)
- [X] T003 Add the toolchain ("text of 1 to 64 bytes: a value, `unknown`, or `not_used` (only `qt`, `platformSdk`)"), its
  missing list and its JSON in `include/midigenesis/core/build_provenance.h` and `src/core/build_provenance.cpp`; keep
  `--version --json` as it is (FR-008)
- [X] T004 Store `build` with every version and read it back in `src/workspace/service.cpp` and
  `include/midigenesis/workspace/service.h`; "Another key, a missing key or a value out of bounds is damage of the record" (FR-001)

## Phase 3: User Story 1 - Find the first version that no longer replays (P1)

**Goal**: one command names the first differing version, part and event.

**Independent Test**: `backlog.mg_2609.ac01_*`

- [X] T005 [US1] Write the cases in `tests/cli/studio/reports/song_replay_check.cpp`: all reproduced, one changed note,
  edited by hand, plan that no longer compiles, a side that ends early, author and model per version, limits stated
- [X] T006 [US1] Read a song's stored compile switches in one place and find the first differing event in
  `include/midigenesis/mgl/replay.h` and `src/mgl/replay.cpp`; use the former in `src/cli/studio/studio_reproduce.cpp` (FR-002, FR-004)
- [X] T007 [US1] Replay a history in `include/midigenesis/workspace/history_replay.h` and `src/workspace/history_replay.cpp`,
  at most 10 000 versions (FR-002 to FR-005)
- [X] T008 [US1] Add `studio song replay` in `src/cli/studio/studio_song_replay.cpp` (FR-002, FR-005, FR-007)

## Phase 4: User Story 2 - Compare the tools of two builds (P1)

**Goal**: exact versions, with the missing ones named.

**Independent Test**: `backlog.mg_2609.ac07_two_builds`, `backlog.mg_2609.ac02_toolchain`

- [X] T009 [US2] Add the two-build, older-version, damaged-record and form cases to
  `tests/cli/studio/reports/song_replay_check.cpp`; a workspace closed and opened again in
  `tests/workspace_qt/test_workspace_sqlite.cpp`
- [X] T010 [US2] List builds, missing and differing values in `src/workspace/history_replay.cpp` (FR-006)
- [X] T011 [P] [US2] Add the toolchain to the run record in `tools/evidence/kit/run/run.cpp` (FR-008)

## Phase 5: User Story 3 - An export keeps how the song was made (P2)

**Goal**: seed, settings and model in the folder; a changed file is refused.

**Independent Test**: `backlog.mg_2609.ac04_creation`, `backlog.mg_2609.ac06_changed_file_refused`

- [X] T012 [US3] Add both cases in `tests/cli/studio/reports/song_replay_check.cpp`
- [X] T013 [US3] Write `environment.toolchain` and `creation` (`seed`, `planSha256`, `parameters`, `servedModel`; "null when
  not recorded") in `src/export/package.cpp`; give the model in `src/cli/studio/studio_album_export.cpp` (FR-008, FR-009)
- [X] T014 [US3] Check a bundle's listed files in `src/export/package.cpp` and before the replay in `src/cli/main.cpp` (FR-010)

## Phase 6: User Story 4 - Audit records name their build (P2)

**Goal**: each new audit row has its build; the chain is unchanged.

**Independent Test**: `backlog.mg_2609.ac09_audit_build`

- [X] T015 [US4] Add the case in `tests/cli/studio/reports/song_replay_check.cpp`
- [X] T016 [US4] Write and read the `provider.audit.build` event in `src/workspace/provider_audit.cpp`; count rows per build
  in `src/cli_ws/ws_cli.cpp` (FR-011)

## Phase 7: Polish

- [X] T017 Update `docs/guides/professional.md`, the interface index and the gate's lists of dropped tests
- [X] T018 Run the tests of the touched areas, plant one fault per story and record the results in `analysis.md`

## Dependencies

T002, T003, T004 in this order, before all stories. T006, T007, T008 in this order. T010 after T007. T013 to T016 need only T003.

## Parallel example

T011 is in another program than T013 and T016.

## Implementation strategy

US1 and US2 first: they answer the question of the feature. US3 and US4 add the records around it.

## Phase 8: Convergence

- [ ] T019 Test the states `failed` (with the first message), `edited` and `no_plan` in
  `tests/cli/studio/reports/song_replay_check.cpp` per FR-003 (partial)
