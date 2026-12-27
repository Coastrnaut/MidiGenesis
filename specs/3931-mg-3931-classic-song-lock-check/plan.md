# Implementation Plan: A lock holds in a classic song as it does in a song folder

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3931-mg-3931-classic-song-lock-check/spec.md`

## Summary

The person's lock rule stands inside `WorkspaceService::prepare`. It moves, unchanged, into a small Qt-free module
`mg::ws` *lock rule*. `prepare` calls it, so song folders keep their answers. `StudioDocument::apply`, `setComposition` and
`approve` call it for the song shown before anything changes, and `apply` calls it before the tempo and key question of
MG-2213. Loading a song is its own unchecked step inside the document. The comparison panel loads its two private copies
with one separate operation that needs a key only that panel can make.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets

**Primary Dependencies**: mg_core (orchestration locks, workspace service), Qt 6 Widgets (studio only)

**Storage**: none new; project files and stored versions keep their format

**Testing**: CTest: `core.lock_rule` (Qt-free) and `test_classic_lock_rule` (offscreen); `test_tempo_key_lock_warning`
follows the changed question; the existing workspace lock checks run unchanged

**Target Platform**: Windows x64 (of record), Linux, macOS

**Project Type**: desktop app over one Qt-free core

**Performance Goals**: an edit of a song without locks does no note comparison; with locks the cost is that of the check a
song folder already makes per edit

**Constraints**: no Qt in mg_core; offline; folder codes and texts unchanged

**Scale/Scope**: 1 new core module, 3 document functions, 1 panel, about 150 lines moved or added besides tests

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: no new tool or dependency. PASS
- II. Offline, deterministic core: pure functions of two songs. PASS
- III. Modular engines: the rule is in the core and used by service and studio. PASS
- IV. MIDI correctness: no MIDI change. PASS
- V. Proportionate verification: one core check, one studio table, four planted faults (SC-003). PASS
- VI. No unsupported claims: none made. PASS
- VII. Provenance, privacy: nothing recorded or sent. PASS
- Studio 2.0: "enforce track, chord and note locks" now also holds in classic songs; user approval stays explicit. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3931-mg-3931-classic-song-lock-check/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/lock-rule.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/workspace/lock_rule.h   LockDelta, LockStep, checkLockRule, checkPersonEdit, checkPersonApproval
src/workspace/lock_rule.cpp                 their definitions (moved from service.cpp and document_bridge.cpp)
src/workspace/service.cpp                   prepare calls them
src/workspace/document_bridge.cpp           gestureKind uses LockDelta
src/gui/document.{h,cpp}                    the checks, the unchecked loads, the order of check and question
src/gui/timeline_compare_panel.cpp          the comparison load
tests/core_standalone/lock_rule_check.cpp   core.lock_rule
tests/workspace/CMakeLists.txt              its registration
tests/gui/test_classic_lock_rule.cpp        the table of edits, approval, going back, loading, comparison, question
tests/gui/test_tempo_key_lock_warning.cpp   sections and regions refused, the track question kept
tests/gui/test_timeline_compare_panel.cpp   two songs with different locks (if the panel's test has no such case)
specs/2213-…/amendments/001.md              which part of MG-2213 this feature replaces
```

**Structure Decision**: the ledger scope names `src/orchestration` for the shared function. It is placed in
`src/workspace` instead: its codes are `ws.service.*` and its texts use `workspace/scope_check.h`. Both are mg_core.

## Complexity Tracking

No violations.
