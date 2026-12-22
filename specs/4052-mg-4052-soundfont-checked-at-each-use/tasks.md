# Tasks: A sound file changed after its approval is not played or exported unnoticed (MG-4052)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/check-at-use.md
**Tests**: requested (FR-008, US3); they go the person's way in the studio offscreen.

## Phase 1: Setup

- [x] T001 Create tests/gui/test_soundfont_check_at_use.cpp (offscreen MainWindow, temporary settings folder, synthetic SoundFonts A and B written like test_instrument_preview's writeSf with different payloads, MG_FAKE_FLUIDSYNTH) and reconfigure (tests/gui is globbed)

## Phase 2: Foundational

- [x] T002 [P] Declare `Result<exporter::SoundFontInfo> soundFontFingerprint(const QString& path)` in include/midigenesis/qt/fluidsynth_loader.h (MG-1347's remembered fingerprint: one stat for a settled file) and define it over the existing fingerprint() in src/qt/fluidsynth_loader.cpp
- [x] T003 In src/gui/instrument_preview.h/.cpp keep the settings of the last resolution (lastSettings_) and the fingerprint seen then (seen_: the SHA-256, "missing:<code>", or empty when nothing is checked: no library, no SoundFont or the oscillator chosen); resolve() builds the settings from the fields and calls the new resolveWith(settings)
- [x] T004 In src/gui/instrument_preview.cpp add ensureCurrent(): seen_ empty → nothing; fingerprint now equal to seen_ → nothing; else resolveWith(lastSettings_) (banner, status, backendChanged); make backend() non-const and call it first; call it at the start of preview()

## Phase 3: User Story 1 - A replaced sound file is not played (P1)

**Independent test**: approve A, Apply, preview; replace with B with the window open; Preview, Play, key audition and instrument audition use the oscillator with the banner shown before the transport changes.

- [x] T005 [US1] Slot replacedFileNotPlayed in tests/gui/test_soundfont_check_at_use.cpp: through the panel's fields and buttons (fluidLibraryPath, soundFontPath, soundFontLicense, soundFontApprover, soundFontApprove, previewPlay) approve A and preview with FluidSynth; replace the file by B; a probe on TransportService::stateChanged records at the first change after each action whether instrumentFallback is shown and the resolution's code; Preview (previewPlay button), Play (togglePlayback), a key audition (KeyAuditionStrip over keyAuditioner(), Space) and an instrument browser audition (previewPitch) each must use the oscillator with soundfont.unapproved and the banner (naming B's SHA-256 prefix) shown at that first change; the paused load (loadSongPaused) and the meter measure (measureMeters) also give the oscillator; soundfonts.json has the same bytes before and after (FR-007); writing A back gives FluidSynth at the next Preview

## Phase 4: User Story 2 - The export names only the sound file it used (P1)

- [x] T006 [US2] Slot exportNamesOnlyRenderedSoundFont in tests/gui/test_soundfont_check_at_use.cpp: approve A, Apply, export a bundle with audio (exportBundleTo): preview.wav.soundfont.json names A's SHA-256 and licence; replace with B, export again: no preview.wav.soundfont.json and no file of the bundle contains A's SHA-256 or its licence text

## Phase 5: User Story 3 - The check is shown to matter (P2)

- [x] T007 [US3] Slot keptResultPlanted in tests/gui/test_soundfont_check_at_use.cpp: the oracle usedReplacedFile(observation) (FluidSynth used with a fingerprint that is not the file on disk) is empty for the observations of T005 and reports the observation built from the result kept before the replacement

## Phase 6: Polish

- [x] T008 Slot deletedFileMissingAndSettledCost in tests/gui/test_soundfont_check_at_use.cpp: with A's modification time set an hour back, a second Preview reads it 0 more times (soundFontFingerprintReads); after deleting A, Preview uses the oscillator with soundfont.missing
- [x] T009 Register (in tests/fluidsynth/CMakeLists.txt beside the substitute library, which defines MG_FAKE_FLUIDSYNTH for the file) backlog.mg_4052.ac01 (replacedFileNotPlayed), ac02 (exportNamesOnlyRenderedSoundFont), ac03_planted (keptResultPlanted) and ac04_missing (deletedFileMissingAndSettledCost) in tests/qt/CMakeLists.txt (offscreen, TIMEOUT 600, RESOURCE_LOCK qt-offscreen) and the glob test test_soundfont_check_at_use with TIMEOUT 900
- [ ] T010 Build mg_studio_tests through the token (when the lead frees the slot) and run "^(backlog\.mg_4052\.|test_soundfont_check_at_use|test_instrument_preview|test_fluidsynth_loader|backlog\.cap_0061|test_audio_integration|test_key_audition|test_instrument_browser|test_export)" plus governance.(interface_index|r6_test_honesty)

## Dependencies

T001 → T002, T003 → T004 → T005..T008 → T009 → T010. T002 and T003 touch different files ([P]). US1, US2 and US3 depend only on T004.

## Implementation strategy

MVP: T002-T005 (the check and the person's journey). Then the export (T006), the planted oracle (T007) and the edge slot (T008).
