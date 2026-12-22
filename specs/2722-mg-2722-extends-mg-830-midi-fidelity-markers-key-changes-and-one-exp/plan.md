# Implementation Plan: MG-2722 import key trust and duplicated notes; MG-830 residuals proved

**Branch**: `feat/r7-g091-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two new import warnings in the one SMF import (src/midi/smf.cpp): import.duplicate_note while pass 2 pairs note-ons and
note-offs, and import.key_untrusted after the parts are made. Nothing else in the import result changes and no export
changes. The other asks are proved with this id's own tests over MG-648/MG-830/MG-1225/MG-2723, or proposed as a split.

## Technical Context

**Language/Version**: C++20 (MSVC, warnings as errors)
**Primary Dependencies**: mg_core (midi, export for the proofs); no Qt, no network
**Storage**: none
**Testing**: CTest, driver `tests/core_standalone/mg2722_import_trust_check.cpp`, tests `backlog.r8_449.ac03..ac06`
**Target Platform**: Windows x64 (Linux/macOS build the same code)
**Project Type**: library (mg_core)
**Performance Goals**: one extra lookup per note-on; one pass over the notes
**Constraints**: imported songs unchanged; export bytes unchanged; existing goldens unchanged
**Scale/Scope**: two warnings, four tests

## Constitution Check

- Qt-free core: midi module only. PASS
- Offline default: no provider, no network. PASS
- Preserve hashes: warnings only; no song or file changes. PASS
- Spec Kit workflow: this folder. PASS

## Project Structure

```text
src/midi/smf.cpp                                   duplicate-note and key-trust warnings
include/midigenesis/midi/smf.h                     codes documented beside the ImportWarning list
tests/core_standalone/mg2722_import_trust_check.cpp new
tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

**Structure Decision**: inside the import, where note pairing already happens and the key is settled.

## Complexity Tracking

None.

## Post-design Constitution Check

Re-checked after data-model.md and the contract: PASS on every row.
