# Tasks: MG-3021 Seam edit preview

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/seam-preview.md](contracts/seam-preview.md)

## Phase 1: Setup

- [X] T001 Declare `SeamPreviewOptions`, `TakeKind`, `TrackChange`, `Take`, `SeamPreview`, `seamEditPreview`, `auditionCopy`, `checkSeamPreview` and `seamPreviewToJson` (schema `midigenesis.seam_preview/1`) in include/midigenesis/arrange/seam_preview.h

## Phase 2: Foundational

- [X] T002 Implement seam and window resolution ("1 ≤ seam < sections", windowBars "1..4"), the refusals `seam.no_seam`, `seam.range`, `seam.window`, `seam.locked`, and the per-track lock test (track lock, notes region lock over the window, locked notes kept) in src/arrange/seam_preview.cpp

## Phase 3: User Story 1 - four takes of one seam (P1)

**Independent test**: `ctest -R "^core\.seam_edit_preview$"` (core part).

- [X] T003 [US1] Implement the tension rule (FR-003) and the texture rule (FR-004), the combined take (texture over tension), the change counts and arrival per track, and the audition window "auditionStart = max(0, barToTick(bar(windowStart) − 1)); auditionEnd = min(endTick, barToTick(bar(seam) + 1))" in src/arrange/seam_preview.cpp
- [X] T004 [US1] Implement `checkSeamPreview` with the rules order, untouched, settings, outside_window, tension_dimension, texture_dimension, velocity_lowered, combined, audition_window, and `auditionCopy` and `seamPreviewToJson`, in src/arrange/seam_preview.cpp
- [X] T005 [US1] Write tests/core_standalone/seam_preview_check.cpp: planted four-track song (lead, bass, pad locked, drums) with two sections and a chord at the seam; the rules of US1 scenarios 1-6; the five planted faults of SC-002 refused with their rule; refusals; determinism; write the planted song to the folder given as argument
- [X] T006 [US1] Register `core.seam_edit_preview` in tests/arrangement.cmake (core check alone when there is no `midigenesis` target)

## Phase 4: User Story 2 - the command (P2)

- [X] T007 [US2] Implement `midigenesis seam-preview` in src/cli/seam_preview_cli.cpp (exit codes 0/2/3/4 of the contract; refuse a non-empty DIR; write 8 MIDI files and seam-preview.json) and add it to the midigenesis sources in src/CMakeLists.txt and the dispatch and usage text in src/cli/main.cpp
- [X] T008 [US2] Write tests/cli/seam_preview.cmake (first line `cmake_minimum_required(VERSION 3.25)`): run the core check, then the command; check 9 files, schema, four takes, the shared audition window, exit 2 on `--seam 0`, exit 3 on a non-empty folder; and register it as the CLI form of `core.seam_edit_preview` in tests/arrangement.cmake

## Phase 5: Polish

- [X] T009 Regenerate tests/resources/generated/reference/interfaces/interface-index.json (new command and schema) and check it (0 defects); run `mg_repo_check cmake-script-policy`
- [X] T010 Re-run `cmake --preset windows-msvc-ninja`, build `seam_preview_check midigenesis`, run `^core\.seam_edit_preview$` and the CLI suite regex through the tokens

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006; T007 needs T004; T008 needs T005 and T007; T009, T010 last. MVP = US1.

## Phase 6: Convergence

- [X] T011 Name the `audition_sha256` field that seam-preview.json writes per take in contracts/seam-preview.md per FR-010 (unrequested)
- [X] T012 Cover exit code 4 (a song file that cannot be read) in tests/cli/seam_preview.cmake per FR-010 (partial)
