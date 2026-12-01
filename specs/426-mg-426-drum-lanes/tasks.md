# Tasks: MG-426 Drum lanes

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/drums-contract.md](contracts/drums-contract.md)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [ ] T001 Merge main until MG-421..MG-425 are present (audition bridge) and rebuild Release in build/windows-msvc
- [ ] T002 [P] Register sources S660, S661 in docs/research/sources.json and docs/research/source-register.md; note in docs/round3/research/drum-lanes.md

## Phase 2: Foundational (tests first)

- [ ] T003 [P] Write the independent oracle table (128 lines "note<TAB>name-or-empty") from S661 in tests/fixtures/pianoroll/gm_percussion_oracle.txt
- [ ] T004 Write tests/core_standalone/pianoroll_drums_check.cpp (FR-001..FR-008, FR-010, SC-001..SC-004): names vs oracle file, "Note N"/empty, classification over >= 1,000 random tracks with channels -3..20 and random roles, presentation kinds/notices/texts/audition channel, layout rows equal keyboardLayout rows (pitch, y, h) for row heights 1..40 and 200 random scrolls, no pitch-name labels and labels only when rowHeight >= kDrumLabelMinRow ("TrackItems carries channel and role" via Scene::build)
- [ ] T005 [P] Write tests/scripts/pianoroll_drums_oracle.py (own name table, compares the check's `--dump` output, prints "drums oracle: 128 values compared, 0 mismatches")
- [ ] T006 Register core.pianoroll_drums and core.pianoroll_drums_oracle in tests/pianoroll.cmake; add a stub drums.h so the check compiles; record the failing run in .autonomy/evidence/MG-426/red-phase.log

## Phase 3: User Story 1 - read drum rows by name (P1)

- [ ] T007 [US1] Implement include/midigenesis/pianoroll/drums.h and src/pianoroll/drums.cpp: gmPercussionName (35..81, "" otherwise), laneLabel, laneDescription "Drum lane <name> (<n>)", drumLaneLayout (rows = keyboardLayout geometry, labelled iff rowHeight >= kDrumLabelMinRow)
- [ ] T008 [US1] Paint drum lanes in src/gui/pianoroll_keyboard.cpp (flat rows, separators, names, no black keys) and set accessible descriptions from laneDescription; `setLanePresentation`, `currentLaneLayout`

## Phase 4: User Story 2 - correct channel mapping (P1)

- [ ] T009 [US2] Add `channel`, `role` to TrackItems in include/midigenesis/pianoroll/scene.h / src/pianoroll/scene.cpp
- [ ] T010 [US2] Implement isPercussionChannel, isValidChannel and both lanePresentation overloads with the contract texts in src/pianoroll/drums.cpp
- [ ] T011 [US2] LayeredRollWidget computes the presentation on scene/layer/active changes, includes the notice in modeText and the accessible description, emits lanePresentationChanged; the attached keyboard follows (src/gui/pianoroll_raster.cpp, src/gui/pianoroll_keyboard.cpp)

## Phase 5: User Story 3 - optional pitch view (P2)

- [ ] T012 [US3] setPitchView/pitchView and Ctrl+Shift+D in src/gui/pianoroll_raster.cpp; PercussionPitchView shows the MG-416 piano labels

## Phase 6: User Story 4 - audition and note labels (P2)

- [ ] T013 [US4] ChannelAuditionOutput seam in include/midigenesis/pianoroll/keyboard.h; strip sets the channel before noteOn; connect to the MG-425 bridge if it exposes a channel
- [ ] T014 [US4] Drum names appended to note labels of percussion tracks in drum-lane mode (theme wrapper in src/gui/pianoroll_raster.cpp)
- [ ] T015 [US1-US4] tests/gui/test_layered_roll_drums.cpp: drum track strip descriptions, switching, notice, toggle, audition channel 9 on a recording output, note label suffix, song byte-identical after 100 toggles/switches

## Phase 7: Polish

- [ ] T016 Release build -j 16, targeted ctest (drums, keyboard, raster suites), Qt-free core build and core ctest; logs in .autonomy/evidence/MG-426/verification.log
- [ ] T017 [P] Capability row / docs: docs/round3/research/drum-lanes.md, research review inventory; run python -I scripts/research_check.py

## Dependencies

T001 before T013; T003..T006 before T007..T015; US1 and US2 share drums.cpp (sequential); US3/US4 after US2.

## Real-validation (optional, owner)

Listening to the drum audition on a real instrument path is not part of this gate.
