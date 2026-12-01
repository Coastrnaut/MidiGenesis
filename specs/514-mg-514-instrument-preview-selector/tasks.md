# Tasks: MG-514 Instrument preview selector

**Input**: spec.md, plan.md, data-model.md, contracts/instrument_source.md, research.md
**Tests**: Required (test-first). The red-phase log goes to `.autonomy/evidence/MG-514/red-phase-build.log`.

## Phase 1: Setup

- [X] T001 Register S482 and S483 in `docs/research/sources.json` and `source-register.md`, and write `docs/round3/research/mg-514-instrument-preview-selector.md`

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write `tests/unit/test_instrument_source.cpp`: the 6-row decision table from data-model.md, the name round trip with `instrument.bad_source`, and approved-SoundFont filtering (unapproved and missing license/approver excluded), dedupe by SHA-256 (case-insensitive), sort by name, and `describeRights`
- [X] T003 [P] Write `tests/core_standalone/instrument_source_check.cpp` and register `core.instrument_source_standalone` in `tests/CMakeLists.txt`
- [X] T004 [P] Extend `tests/qt/test_fluidsynth_loader.cpp`: `audio/instrumentSource` round trip (an unknown value is read as automatic); with source=oscillator and the valid substitute library and an approved SoundFont, the resolution is the oscillator with `instrument.oscillator_selected` and an empty `fluidVersion` (library not loaded); with source=fluidsynth and an unapproved SoundFont, `fellBack` is set and the banner states the cause; `approvedSoundFonts(manifests)` lists the approval
- [X] T005 [P] Extend `tests/gui/test_instrument_preview.cpp`: the new widgets `instrumentSource`, `instrumentFallback`, `soundFontRights` and `approvedSoundFonts` have accessible names; the banner is hidden for Automatic with nothing configured; it shows for an explicit FluidSynth choice with an unapproved SoundFont and the preview still plays with the oscillator; after approval the rights label shows the license and approver and the list holds the entry; choosing the oscillator makes the next preview use `midigenesis-osc-v1` and invalidates the transport; the choice persists in a new window
- [X] T006 Build Release, and record the red phase

## Phase 3: User Story 1 - Choose the source (P1)

- [X] T007 [US1] Implement `include/midigenesis/export/instrument_source.h` and `src/export/instrument_source.cpp`
- [X] T008 [US1] Extend `AudioBackendSettings`, `BackendResolution` and `resolveBackend` in `include/midigenesis/qt/fluidsynth_loader.h` and `src/qt/fluidsynth_loader.cpp` (oscillator returns before `FluidSynthLibrary::load`)
- [X] T009 [US1] Add the selector and fallback banner to `src/gui/instrument_preview.{h,cpp}` (with the ⚠ text prefix, hidden when not fallen back; a change saves, resolves again and emits `backendChanged`)

## Phase 4: User Story 2 - Rights (P1)

- [X] T010 [US2] Add `approvedSoundFonts(manifestFiles)` and the rights label and approved list to `src/qt/fluidsynth_loader.cpp` and `src/gui/instrument_preview.cpp`; refresh after `recordApproval`

## Phase 5: Polish

- [X] T011 Regenerate the UX inventory (`scripts/ux_inventory.py`) for the new widgets and run `ux.inventory_drift`
- [X] T012 Light checks (Release, targeted ctest, core preset), arch/threat/research checks, and logs and README in `.autonomy/evidence/MG-514/`; commit

## Dependencies

T001 → T002..T005 [P] → T006 → T007 → T008 → T009 → T010 → T011 → T012.

## Implementation strategy

MVP = US1 (explicit source with a visible fallback). US2 adds the rights display on the same panel. Real FluidSynth with a real SoundFont stays an opt-in owner check (`real_fluidsynth.render`).
