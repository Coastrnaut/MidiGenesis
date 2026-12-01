# Tasks: MG-526 Audio integration gate

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/gate.md, quickstart.md
**Tests**: this feature is a gate; the tests are the deliverable (test-first: red-phase log before any fix).

## Phase 1: Setup

- [X] T001 Merge main with MG-521..MG-525 into the worktree branch and record the source revision in .autonomy/evidence/MG-526/README.md

## Phase 2: Foundational

- [X] T002 Write the shared deterministic fixture (4 tracks incl. drums and one muted track, 16 bars 4/4, 120 BPM then 90 BPM at bar 9) and a RenderFingerprint helper (frames, sampleRate, channels, peak, rms, sha256 of little-endian int16) in tests/core_standalone/audio_integration_check.cpp
- [X] T003 Register core.audio_integration (PASS_REGULAR_EXPRESSION "audio_integration_check: OK") and test_audio_integration (RUN_SERIAL) in tests/CMakeLists.txt; build and save .autonomy/evidence/MG-526/red-phase-build.log (test file skeletons referencing the checks before they pass)

## Phase 3: User Story 1 - Full song and region (P1)

- [X] T004 [US1] Core: tempo-map bar boundaries (bar 9 = 16.0 s, bar 13 = 26.667 s, end = 37.333 s), the actual render's length minus the end equals the renderer tail, non-silent, same hash on a second render, in tests/core_standalone/audio_integration_check.cpp (FR-001, FR-002, FR-011)
- [X] T005 [US1] Studio: fullSongPlayback (play action, owner Song, render fingerprint printed [ACTUAL], seek near the end and sync until the Ended event, nothing playing) in tests/gui/test_audio_integration.cpp (FR-001, FR-002)
- [X] T006 [US1] Studio: regionAudition (loop at bar 9..13 boundaries, seek inside keeps the loop, MG-525 next/previous bar move one bar, status text names the bar) in tests/gui/test_audio_integration.cpp (FR-003)

## Phase 4: User Story 2 - A/B (P1)

- [X] T007 [US2] Core: candidate hash differs from song hash; transport state preemption and stale refusal in tests/core_standalone/audio_integration_check.cpp (FR-004, FR-011)
- [X] T008 [US2] Studio: abSwitching (6 alternations: renderCount 2, cacheHits 4, preempted each switch; edit -> stale play refused -> re-render with a new hash; candidate untouched) and metersFollowAudio (valid on song audio, invalid after invalidation) in tests/gui/test_audio_integration.cpp (FR-004, FR-005)
- [X] T009 [US2] Core: streaming of the fixture equals the whole render sample-for-sample in tests/core_standalone/audio_integration_check.cpp (FR-006)

## Phase 5: User Story 3 - Preview and key audition (P2)

- [X] T010 [US3] Studio: previewAndKeyAudition (preview preempts the song, stop leaves nothing playing; key press/release leaves no sounding note; song plays again) in tests/gui/test_audio_integration.cpp (FR-007)

## Phase 6: User Story 4 - Export (P1)

- [X] T011 [US4] Core: planAssistantExport paths and runAssistantExport into a temp folder; song MIDI re-imports with the same notes and end tick; song WAV preview hash equals the render of the same content; no absolute export path in stems metadata, in tests/core_standalone/audio_integration_check.cpp (FR-008)
- [X] T012 [US4] Studio: guidedExport through the export assistant dialog API into a new temp folder, written files equal the plan, WAV preview equals the transport song audio, in tests/gui/test_audio_integration.cpp (FR-008)

## Phase 7: User Story 5 - Device loss (P1)

- [X] T013 [US5] Core: schedule skips the muted track and ends every note; safe reset for sounding notes = note-offs + 64 controller messages, in tests/core_standalone/audio_integration_check.cpp (FR-009, FR-011)
- [X] T014 [US5] Studio: midiOutputLoss (mock output chosen, play, pump half, unplug, pump: Lost, no sends after the failed send, not playing) [MOCK] in tests/gui/test_audio_integration.cpp (FR-009)
- [X] T015 [US5] Studio: midiInputLoss (mock input, arm record, inject, unplug: Lost, take kept for review, revision and score hash unchanged, in-app transport still plays) [MOCK] in tests/gui/test_audio_integration.cpp (FR-009)

## Phase 8: Polish

- [X] T016 ownerPendingListed slot printing the owner-pending list; README in .autonomy/evidence/MG-526/README.md with ACTUAL/LOGICAL/MOCK/OWNER-PENDING sections and the owner steps (FR-010)
- [X] T017 [P] Source S480 (registered) informs MG-526 in docs/research/sources.json and docs/research/source-register.md, research note docs/round3/research/mg-526-audio-integration.md, row in docs/round3/research/research-review.md; run python -I scripts/research_check.py
- [X] T018 Release build, targeted ctest, Qt-free core build and core.audio_integration; logs to .autonomy/evidence/MG-526/

## Optional real validation (owner, not automated, not claimed)

- Speaker listening of the fixture song and the exported WAV; DAW import of the exported folder; real MIDI output and input unplug during playback/recording; audio output device removal during playback.

## Dependencies

T001 -> T002 -> T003 -> (US phases, any order) -> T016..T018. Core tasks (T004, T007, T009, T011, T013) share one file and run sequentially; studio tasks share one file.

## Implementation strategy

MVP: US1 core + studio. Then US2, US4, US5, US3; polish last.
