# Tasks: Sound cues in the piano roll

**Input**: Design documents from `specs/2218-mg-2218-rs-017-residual-no-sonification-or-earcon-code-in-src-git-gr/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/sound-cues.md

**Tests**: requested by the ledger. A task is ticked only after it was built and run.

## Phase 1: Setup

- [X] T001 Register `backlog.cap_0577.ac01_piano_roll_earcons` in tests/pianoroll.cmake (the file tests/gui/test_roll_sound_cues.cpp registers itself as `test_roll_sound_cues`)

## Phase 2: Foundational

- [X] T002 Write `placeAt`, `listenStep` and `cueSound` in include/midigenesis/pianoroll/sound_cues.h and src/pianoroll/sound_cues.cpp: "locked, note, rest (checked in this order)"; cue "at most 0.25 s; its first and last samples are 0" (FR-002, FR-003, FR-004)
- [X] T003 Write tests/core_standalone/pianoroll_sound_cues_check.cpp: every lock kind, precedence, step with and without snapping, both ends, three different cues, unreadable lock list (FR-001 to FR-004, SC-001, SC-003)

## Phase 3: User Story 1 - Hear where I am (P1)

**Goal**: N, Shift+N and the note cursor say and sound the place.
**Independent Test**: a note, an empty beat and a locked bar.

- [X] T004 [US1] Bind N and Shift+N, say the place and emit `placeReached` in src/gui/pianoroll_raster.h and src/gui/pianoroll_raster.cpp; also after a note cursor move (FR-001, FR-005)
- [X] T005 [US1] Write src/gui/roll_sound_cues.h and src/gui/roll_sound_cues.cpp: play the cue unless the shared transport plays; no change of the transport (FR-007, FR-008)
- [X] T006 [US1] Write tests/gui/test_roll_sound_cues.cpp: walk with cues on, playing transport, song and history unchanged (SC-001, SC-004)

## Phase 4: User Story 2 - Turn the cues off (P1)

**Goal**: one remembered switch.
**Independent Test**: off, walk, count; start again.

- [X] T007 [US2] Add the checkable View command in src/gui/mainwindow.cpp with the stored choice, off at first (FR-006)
- [X] T008 [US2] Extend tests/gui/test_roll_sound_cues.cpp: off plays none, the text still appears, the choice survives a new window (SC-002)
- [X] T009 [US2] Add the command to src/shell/levels.cpp, resources/ux/ia-catalogue.json and the maps in tests/cli/studio, and the keys to src/gui/shortcut_help.cpp and tools/repo_check/data/ux/keyboard.md (FR-001, FR-006)

## Phase 5: Polish and proof

- [X] T010 Build and run the two tests, the roll suites and the shell and catalogue checks
- [X] T011 Planted faults: one cue for every class, and no cue; record the failing lines in evidence/results.md of this folder, remove the plants and rerun (SC-003)

## Dependencies

T002 before T003, T004 and T005; T004 and T005 before T006; T007 before T008 and T009; T011 last. T004 and T009 can be done side by
side.

## Implementation Strategy

The core part first, then the roll, then the switch.
