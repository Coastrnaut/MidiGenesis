# Tasks: Bundle manifest names the renderer, SoundFont and versions (MG-3483)

**Input**: specs/3483-mg-3483-bundle-renderer-identity/ (spec, plan, data-model, contracts/bundle-renderer-entry.md)
**Tests**: requested (test-first); targeted CTest `export.bundle_safety`, plus `unit.render_evidence` as a regression.

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/3483-mg-3483-bundle-renderer-identity/ (done, next step, commands)

## Phase 2: Foundational

- [X] T002 Add `std::string version = "unknown";` as the fourth member of `SoundFontUse` and a virtual `std::string rendererVersion() const { return "unknown"; }` on `SynthBackend` in include/midigenesis/export/package.h
- [X] T003 Declare `std::string soundFontFileVersion(const std::string& path);` ("<major>.<minor two digits>" from the SF2 LIST/INFO `ifil` chunk within the first 4096 bytes, else `unknown`) and `rendererVersion()` override on FluidSynthBackend in include/midigenesis/export/fluidsynth.h

## Phase 3: User Story 1 - the entry names renderer, SoundFont and versions (P1)

**Independent test**: cases r1, r2 of bundle_safety_check.

- [X] T004 [US1] Test first: add a test backend (oscillator render, reports a planted SoundFont and version "2.3.4") and cases r1 (entry with all five values: name, version "2.3.4", soundfont name, sha256, version "2.01" from a planted SF2 header file) and r2 (header without ifil gives soundfont version `unknown`) in tests/export/bundle_safety/bundle_safety_check.cpp with lines in tests/export/bundle_safety/expected.txt
- [X] T005 [US1] Implement `soundFontFileVersion` and FluidSynthBackend `soundFont()` filling `version`, `rendererVersion()` returning `version()` in src/export/fluidsynth.cpp
- [X] T006 [US1] Write `audio.renderer` {name: nameFor(song), version: rendererVersion() cut at 64 bytes UTF-8 safe, soundfont {name, sha256 lower-case, version}} only when `soundFont()` is set in src/export/package.cpp

## Phase 4: User Story 2 - another SoundFont, planted faults (P1)

**Independent test**: cases r3, r4, r5 of bundle_safety_check.

- [X] T007 [US2] Test first: cases r3 (two SoundFonts give different entries; repeat export with one gives the same manifest bytes), r4 (planted: entry removed, file list kept consistent, check refuses `bundle.changed`), r5 (planted: entry sha256 changed, refused naming both hashes), and unchanged SoundFont bundle passes, in tests/export/bundle_safety/bundle_safety_check.cpp and expected.txt
- [X] T008 [US2] Extend `checkBundleFiles` with the renderer-entry rule of contracts/bundle-renderer-entry.md (only when `files` lists `preview.wav.soundfont.json`; compares renderer name, SoundFont name and SHA-256 with the record) in src/export/package.cpp and its comment in include/midigenesis/export/package.h

## Phase 5: User Story 3 - oscillator bundles unchanged (P1)

- [X] T009 [US3] Test: case r6 (oscillator bundle has no `renderer` key and passes the check) in tests/export/bundle_safety/bundle_safety_check.cpp and expected.txt; existing expected lines unchanged

## Phase 6: Polish

- [X] T010 Build mg_core_tests through the token and run `ctest -R "^(export\.bundle_safety|unit\.render_evidence|governance\.(interface_index|r6_test_honesty))$"`; all pass
- [X] T011 Remove RESUME.md; final commit

## Dependencies

T002-T003 before all stories; T004 before T005-T006; T007 before T008; US2 needs US1's writer; T010 after all.

## Parallel opportunities

T002 and T003 are in different headers ([P] possible); stories are sequential because they share package.cpp and the test file.

## Implementation strategy

MVP = US1 (the entry); then the check (US2) and the oscillator guard (US3).

Run 2026-12-22: export.bundle_safety, test_render_evidence (the unit.render_evidence name in T010 is registered as test_render_evidence), oracle.export_bundle, core.soundfont_record, cli.av_package, governance.interface_index and governance.r6_test_honesty pass in the 550-test targeted run.
