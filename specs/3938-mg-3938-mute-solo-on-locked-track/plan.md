# Implementation Plan: Mute, solo and group of a locked track stay available in a song folder

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3938-mg-3938-mute-solo-on-locked-track/spec.md`

## Summary

The shared lock rule already has the exception (`ListeningAids::Allowed`, MG-3931). A change request now carries it, strict by default.
Only the studio's document sets it, on its bridge to the folder; the bridge passes it on with edits, undo, redo and restore. The service
honours it only for the person in an interactive program and only for these kinds of change.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), Qt 6 for the studio, CMake presets

**Primary Dependencies**: mg_core (`workspace/lock_rule`, `service`, `document_bridge`, `autosave`), `StudioDocument`

**Storage**: no format changes; the declaration is not stored

**Testing**: CTest `core.lock_rule` (service cases), `test_classic_lock_rule` (both kinds of song, delay of 500 ms), `test_track_mixer`,
`test_track_manager_panel`

**Target Platform**: Windows x64 (of record), Linux, macOS

**Project Type**: desktop program over one Qt-free core

**Performance Goals**: no further comparison of songs

**Constraints**: strict unless declared (FR-004); one source for the check before the edit and the check when storing (FR-005)

**Scale/Scope**: one field, one setting of the bridge, three places that read it

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: PASS
- II. Offline, deterministic core: PASS
- III. Modular engines: rule in the core, declaration in the studio, no Qt in the core. PASS
- IV. MIDI correctness: not touched. PASS
- V. Proportionate verification: values, protected properties and other writers each have a case; two planted faults. PASS
- VI. No unsupported claims: PASS
- VII. Provenance, privacy: author and kind of each version as before. PASS
- Locks enforced everywhere: the exception is narrow, and it is what specs 438 and 516 say. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3938-mg-3938-mute-solo-on-locked-track/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/listening-aids.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/workspace/service.h, src/workspace/service.cpp                  # ChangeRequest::listeningAids, restore()
include/midigenesis/workspace/document_bridge.h, src/workspace/document_bridge.cpp  # the setting of the bridge
include/midigenesis/workspace/autosave.h, src/workspace/autosave.cpp                # the store job carries it to the writer thread
src/gui/document.cpp                                                                # set after attach and branch switch; locksAllow
tests/core_standalone/lock_rule_check.cpp
tests/gui/test_classic_lock_rule.cpp, test_track_mixer.cpp, test_track_manager_panel.cpp
```

**Structure Decision**: no new files in the product.

## Complexity Tracking

No violations.
