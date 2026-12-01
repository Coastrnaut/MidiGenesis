# Tasks: MG-515 Instrument browser

**Input**: spec.md, plan.md, data-model.md, contracts/instrument_browser.md, research.md
**Tests**: Required (test-first). The red-phase log goes to `.autonomy/evidence/MG-515/red-phase-build.log`.

## Phase 1: Setup

- [X] T001 Register S484 (MIDI.org GM Level 1), and S151 and S482 as additionally informing MG-515, in `docs/research/sources.json` and `source-register.md`; write `docs/round3/research/mg-515-instrument-browser.md`

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write `tests/unit/test_instrument_browser.cpp`: 128 programs with family = program/8 and names equal to `gmProgramName`; search fixture counts (all = 128, "piano" = 8, "string ens" = 4, "1" = program 0, "128" = Gunshot, "0"/"129" none, Bass family = 8, "sax" in Reed = 4); `pitchPreviewEndsInSilence` (last 200 ms silent for pitches 0..127 samples); refusals `preview.bad_pitch`, `preview.bad_program`, `preview.bad_channel`, `preview.bad_length`; `setTrackInstrument` refusals `instrument.no_track`, `instrument.locked`, `instrument.drum_track`, `instrument.bad_program`
- [X] T003 [P] Write `tests/core_standalone/instrument_browser_check.cpp` and register `core.instrument_browser_standalone`
- [X] T004 [P] Write `tests/gui/test_instrument_browser.cpp`: dock, action and accessible names; search via the panel; the audition no-stuck matrix (preempt the song, 21 rapid auditions keep one-note duration, stop gives silence, play-out gives silence, main Play preempts and notifies, the browser's stop leaves the song playing); one undo step with undo/redo exact; drum and locked refusals; song invalidated. Register it RUN_SERIAL (it starts the studio)
- [X] T005 Build, and record the red phase

## Phase 3: User Story 1 - Find (P1)

- [X] T006 [US1] Implement `include/midigenesis/export/instrument_browser.h` and `src/export/instrument_browser.cpp` (`gmFamilyName`, `gmPrograms`, `searchGmPrograms`)

## Phase 4: User Story 2 - Audition (P1)

- [X] T007 [US2] Implement `makePitchPreview` ("lengthTicks 1..3840", "velocity 1..127 (clamped)") in `src/export/instrument_browser.cpp`, and `InstrumentBrowserPanel::previewPitch` and `stopPreview` in `src/gui/instrument_browser.{h,cpp}` through the shared transport with the MG-514 backend

## Phase 5: User Story 3 - Set instrument (P1)

- [X] T008 [US3] Implement `setTrackInstrument` and `InstrumentBrowserPanel::applyToTrack` through `StudioDocument::apply`, with the MG-327 seam comment
- [X] T009 [US3] Add the dock `instrumentBrowserDock`, the action `actionInstrumentBrowser` and `instrumentBrowser()` to `src/gui/mainwindow.{h,cpp}`

## Phase 6: Polish

- [X] T010 Regenerate the UX inventory (`scripts/ux_inventory.py generate`) and run `ux.inventory_drift`
- [X] T011 Light checks (Release, targeted ctest, core preset), arch/research checks, and evidence README in `.autonomy/evidence/MG-515/`; commit

## Dependencies

T001 → T002..T004 [P] → T005 → T006 → T007 → T008 → T009 → T010 → T011.

## Implementation strategy

MVP = US1 + US2 + US3 together (all P1 and small). Real speaker audition is owner-pending.

## Phase 7: Convergence

- [X] T012 Record in `.autonomy/evidence/MG-515/README.md` that `src/qt/playback.cpp` PcmSource is now unbuffered (stale read-ahead audio after a stop or reload; red test `stopLeavesNoBufferedAudio` in `tests/qt/test_transport_service.cpp`) per FR-003 (unrequested)
- [X] T013 Record that the GUI suite lives in `tests/gui/test_instrument_browser_panel.cpp` (CTest target clash with the unit suite `test_instrument_browser`) per T004 (partial)
