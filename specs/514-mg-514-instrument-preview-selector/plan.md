# Implementation Plan: MG-514 Instrument preview selector

**Branch**: worktree branch (spec dir `514-mg-514-instrument-preview-selector`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

- **Core** (mg_core, Qt-free): `include/midigenesis/export/instrument_source.h` and `src/export/instrument_source.cpp` provide `InstrumentSource`, name round trip, `SoundFontRights` with `approvedSoundFonts` and `describeRights`, `FluidAvailability`, and `decideInstrumentSource` (the decision table in data-model.md).
- **Qt adapter** (mg_qtsupport): `AudioBackendSettings` gets a `source` field (`audio/instrumentSource`, where an unknown value means automatic). `resolveBackend` honours it. Oscillator returns before any library is loaded (`instrument.oscillator_selected`). Otherwise the existing MG-294 resolution runs, and its result feeds `decideInstrumentSource`. `BackendResolution` gains `requested`, `fellBack`, `banner`, `soundFontLicense` and `soundFontApprover`. A new `approvedSoundFonts(manifestFiles)` reads the manifests.
- **GUI** (`InstrumentPreviewPanel`): three new widgets, each with an accessible name:
  - `instrumentSource` combo
  - `instrumentFallback` banner label, shown only on fallback and marked with a "⚠" prefix plus text, not colour alone
  - `soundFontRights` label and `approvedSoundFonts` list
  The source change saves the setting, resolves again, and emits `backendChanged` (MainWindow already calls `transport_->invalidateAll()`, FR-006).
- The UX inventory (`docs/round3/ux/inventory.*`) is regenerated for the new widgets.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6 Widgets
**Dependencies**: MG-294 loader/manifest code, MG-512 transport
**Testing**:
- `tests/unit/test_instrument_source.cpp`: the full decision table, names, rights dedupe and sorting
- `tests/core_standalone/instrument_source_check.cpp` (`core.instrument_source_standalone`)
- `tests/qt/test_fluidsynth_loader.cpp`: source persistence; oscillator does not load the library even with a valid substitute path
- `tests/gui/test_instrument_preview.cpp`: the selector, banner, rights and list with the substitute library
**Constraints**: no network, no downloads, no bundled SoundFonts. Existing behaviour (Automatic) is unchanged, so the existing MG-294 tests keep passing.

## Constitution Check

- II/III: offline; the optional integration is user-installed only, with an explicit approval. Pass.
- VII: rights come from the recorded approvals, and there are no legal-clearance claims. Pass.
- V: test-first. Planned.

## Project Structure

```text
include/midigenesis/export/instrument_source.h, src/export/instrument_source.cpp (new)
include/midigenesis/qt/fluidsynth_loader.h, src/qt/fluidsynth_loader.cpp     (source, resolution fields, approved list)
src/gui/instrument_preview.{h,cpp}                                           (selector UI)
tests/unit/test_instrument_source.cpp, tests/core_standalone/instrument_source_check.cpp (new)
tests/qt/test_fluidsynth_loader.cpp, tests/gui/test_instrument_preview.cpp   (extended)
docs/round3/ux/inventory.*                                                   (regenerated)
docs/round3/research/mg-514-instrument-preview-selector.md                   (S482, S483)
```
