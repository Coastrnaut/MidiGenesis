# Implementation Plan: A sound file changed after its approval is not played or exported unnoticed

**Branch**: `fix/mg-4052-soundfont-check` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4052-mg-4052-soundfont-checked-at-each-use/spec.md`

## Summary

The studio keeps one backend result (InstrumentPreviewPanel `res_`), worked out at start-up and on Apply, Record approval
and the source selector. Every sound-making path reads it through the panel's `backend()`: instrument preview, song play
and paused load, the mixer meters, key audition, the instrument browser and the bundle export. The fix puts the check in
that one place: `backend()` (and `preview()`, which reads `res_` itself) first runs `ensureCurrent()`. It takes the
SoundFont's fingerprint through MG-1347's remembered-fingerprint rule (one look at size and times when the file is settled)
and compares it with the fingerprint seen at the last resolution. When they differ, or the file is now missing or present
again, the panel resolves again with the settings it used last time. Resolving sets the banner and status and emits
`backendChanged`, which clears every rendered and cached audio. All of this happens before the caller loads or plays
anything. The export then reads `resolution().usingFluidSynth` after `backend()`, so its sound record follows the new
result.

## Technical Context

**Language/Version**: C++20 (MSVC 2022), Qt 6.11 Widgets for the studio
**Primary Dependencies**: mg_qt (FluidSynth loader, src/qt/fluidsynth_loader.cpp), mg_gui (instrument preview, main window)
**Storage**: none new (the user-local approval manifest is only read)
**Testing**: QtTest in mg_studio_tests (offscreen), the substitute FluidSynth library MG_FAKE_FLUIDSYNTH, synthetic SoundFonts
**Target Platform**: Windows x64 (record); Linux and macOS development builds compile the same code
**Project Type**: desktop application
**Performance Goals**: an unchanged settled file costs one file stat per use (no new full read, FR-005)
**Constraints**: mg_core untouched (no Qt in core); no new setting, menu, command or format; offline
**Scale/Scope**: about 40 lines of product code in 4 files, one new test file

## Constitution Check

- I. Native toolchains: MSVC and CMake only. Pass.
- II. Local-first, offline, deterministic core: no network; mg_core is not changed. Pass.
- III. Safe optional integrations: FluidSynth stays optional and approval-gated; the fallback is visible (MG-514). Pass.
- V. Honest verification: the test follows the person's journey offscreen and has a planted variant (US3). Pass.
- VII. Provenance and licence preservation: the export's sound record names only the sound source that was rendered (FR-004).
  Pass.

Re-check after design: no change, no violation.

## Project Structure

### Documentation (this feature)

```text
specs/4052-mg-4052-soundfont-checked-at-each-use/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── check-at-use.md
├── checklists/
└── tasks.md            # /speckit-tasks
```

### Source Code (repository root)

```text
include/midigenesis/qt/fluidsynth_loader.h  # soundFontFingerprint(path): MG-1347's remembered fingerprint, public
src/qt/fluidsynth_loader.cpp                # the same function over the existing fingerprint()
src/gui/instrument_preview.h/.cpp           # ensureCurrent(); backend() checks first; preview() checks first; last settings kept
src/gui/mainwindow.cpp                      # unchanged callers (all go through backend()); export reads resolution() after it
tests/gui/test_soundfont_check_at_use.cpp   # the person's journey, planted oracle, missing file, settled-file cost
tests/qt/CMakeLists.txt                     # backlog.mg_4052.ac01 / ac02 / ac03_planted / ac04_missing
```

**Structure Decision**: one check point in the panel that every sound path already calls; no change to the core renderer.

## Complexity Tracking

None.
