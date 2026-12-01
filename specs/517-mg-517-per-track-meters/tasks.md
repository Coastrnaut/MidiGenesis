# Tasks: MG-517 Per-track meters

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/meters-api.md, quickstart.md
**Tests**: required (test-first; red-phase log in `.autonomy/evidence/MG-517/`).

## Phase 1: Setup

- [X] T001 Merge main so MG-512 `TransportService` and MG-516 `TrackMixerPanel`/`mixer.h` are present (worktree branch)
- [X] T002 Register sources S540 (EBU Tech 3341 v4) and S480 (Qt 6 QAudioSink) in docs/research/sources.json and docs/research/source-register.md, note in docs/round3/research/mg-517-per-track-meters.md

## Phase 2: Foundational (tests first)

- [X] T003 [P] Write core tests in tests/unit/test_meters.cpp: window peak/RMS oracle (FR-003, SC-001), silence floor -120 dBFS, measurePcm16, bad window error `meters.bad_window`
- [X] T004 [P] Write tests/core_standalone/meters_check.cpp (Qt-free proof, FR-009) and register both in tests/CMakeLists.txt
- [X] T005 Record the red-phase build log (meters sources not yet compiled) in .autonomy/evidence/MG-517/red-phase-build.log
- [X] T006 Implement include/midigenesis/export/meters.h and src/export/meters.cpp (measureWindows, measurePcm16, toDbfs) and add to the mg_core sources in src/CMakeLists.txt

## Phase 3: User Story 1 - observed levels (P1)

- [X] T007 [US1] Test in tests/unit/test_meters.cpp: two tracks (velocity 120 vs 30) stems equal the independent oracle over `stemComposition` render within 0.01 dB; louder track higher; rest windows silent; stopped at 0 gives no level before playback (FR-001, FR-005, SC-001)
- [X] T008 [US1] Implement `measureTrackMeters`, `stemComposition`, `MeterFollower::read` in src/export/meters.cpp
- [X] T009 [US1] Test and implement master from the player's PCM in tests/qt/test_meter_service.cpp and src/qt/meters.cpp (`MeterService::measure`, FR-002)

## Phase 4: User Story 2 - inactive tracks (P1)

- [X] T010 [US2] Test truth table (muted, preview muted, soloed elsewhere, empty) gives Inactive with reason and zero windows in tests/unit/test_meters.cpp (FR-004, SC-002)
- [X] T011 [US2] Test `meterText` texts "Inactive: muted", "Inactive: preview muted", "Inactive: soloed elsewhere", "Inactive: no notes" and "Not measured: <code>" for a stem render error (too-long render) in tests/unit/test_meters.cpp

## Phase 5: User Story 3 - clipping (P2)

- [X] T012 [US3] Test clip fixture latches after the playhead passes the window, stays latched, clears on `resetClips`, quiet fixture never latches; backward seek only reads the new window (FR-006, SC-003) in tests/unit/test_meters.cpp

## Phase 6: User Story 4 - logical mode and invalidation (P2)

- [X] T013 [US4] Test in tests/qt/test_meter_service.cpp: `useDevice=false` gives MeterMode::Logical and the logical label text; reading invalid after invalidate, release, and preemption by InstrumentPreview; `meters.not_song` refusal; stopped and paused readings are silent even with a note at 0 (FR-007, FR-008, SC-004, US1 scenario 3)
- [X] T014 [US4] Implement include/midigenesis/qt/meters.h and src/qt/meters.cpp; add to src/qt/CMakeLists.txt; register test (Qt test, not studio)

## Phase 7: GUI integration

- [X] T015 Test in tests/gui/test_track_mixer.cpp (RUN_SERIAL): Meter column texts, `mixerMeterMode` shows the logical label, `mixerMeterReset` clears CLIP, inactive text for a muted row, accessible names (FR-011); undo stack count and score unchanged by measuring (FR-010); a track deleted after loading has no meter row
- [X] T016 Implement Meter column, mode label, reset button and 100 ms lookup timer in src/gui/track_mixer.{h,cpp}; MainWindow measures after a song claim when the mixer dock is visible and on dock show (src/gui/mainwindow.cpp)
- [X] T017 Update docs/round3/ux inventory/capability map if the UX checks require the new object names

## Phase 8: Polish and verification

- [X] T018 Memory bound test: 10-minute 16-track timeline `bytes()` < 1 MB computed from window counts (SC-005 below 4 MB, NFR-001) in tests/unit/test_meters.cpp
- [X] T019 Release build (-j 16), targeted ctest (meters, meter_service, track_mixer, transport, mixer), core-only build + core ctest; save logs in .autonomy/evidence/MG-517/
- [X] T020 Run python -I scripts/research_check.py; write .autonomy/evidence/MG-517/README.md (what ran, logical-only evidence, device/speaker checks owner-pending)

**Optional real validation (owner, not claimed)**: play with a real device and compare the Meter column against an external meter.

## Dependencies

T001 → all. T003-T005 before T006. US1 (T007-T009) before US3/US4. GUI (T015-T016) after T014. T019-T020 last.

## Parallel opportunities

T003/T004; T010/T011/T012 (same file, sequential edits but independent asserts); T002 with any.

## Implementation strategy

MVP = US1 + US2 (observed levels and inactive states) in core; then the service, clipping and GUI.

## Phase 9: Convergence

- [X] T021 Add a studio test in tests/gui/test_track_mixer.cpp where a clipping chord latches " CLIP" in the Meter column after the playhead passes it and `mixerMeterReset` clears it per T015/FR-006 (partial)
