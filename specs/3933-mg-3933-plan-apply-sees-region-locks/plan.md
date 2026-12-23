# Implementation Plan: Plans and workbench proposals respect locked bars

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3933-mg-3933-plan-apply-sees-region-locks/spec.md`

## Summary

`mgl::compositionHasLocks` also answers yes for region locks, so the two callers that compile a plan pass the open song as
base, and the compiler (which already carries region locks and note ids over, MG-3558) keeps what is locked. The plan editor
and the workbench then ask `orch::checkLocksBeforeSaving` about the song they are about to make. The workbench comparison
asks the same function and takes its text. `wb::lockSnapshot` gets two new parts, written only when the song has locked
sections or region locks.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets

**Primary Dependencies**: mg_core (`mgl`, `orch`, `orch::wb`, `core/region_locks`), Qt 6 Widgets (studio only)

**Storage**: no format changes; `lock_table_sha256` in stored evidence keeps its value (FR-006)

**Testing**: CTest `core.composer_workbench_standalone` (Qt-free), `test_mgl_editor_support`, `test_composer_workbench_core`,
`test_mgl_editor` and `test_composer_workbench` (offscreen, classic song and song folder)

**Target Platform**: Windows x64 (of record), Linux, macOS

**Project Type**: desktop app over one Qt-free core

**Performance Goals**: a preview in the plan editor makes the song once more, only when it has locks; typing stays as it is

**Constraints**: the rule and its texts (MG-3558) are used, not changed; offline

**Scale/Scope**: five source files, about 90 lines besides tests

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: nothing new. PASS
- II. Offline, deterministic core: same plan, seed and song give the same result and the same answer. PASS
- III. Modular engines: rule and record stay in the Qt-free core. PASS
- IV. MIDI correctness: songs without locks byte for byte as before (FR-007). PASS
- V. Proportionate verification: five test programs that exist, two planted faults (SC-005). PASS
- VI. No unsupported claims: none. PASS
- VII. Provenance, privacy: no new data, no request. PASS
- Studio 2.0: locks enforced, explicit approval. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3933-mg-3933-plan-apply-sees-region-locks/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/plan-lock-check.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
src/mgl/editor.cpp                       compositionHasLocks: region locks, also unreadable ones
src/orchestration/workbench.cpp          lockSnapshot: region locks and protected bars; preview and approval ask the rule
src/orchestration/fix_preview.cpp        uses compositionHasLocks only
src/gui/mgl_editor.{h,cpp}               preview and Apply make the song and ask the rule
src/gui/composer_workbench.cpp           Load plan asks the rule before the song changes
src/workspace/plan_bridge.cpp             sameMusic leaves region locks out, so locking bars keeps the plan (FR-010)
tests/core_standalone/composer_workbench_check.cpp, tests/unit/test_mgl_editor_support.cpp,
tests/unit/test_composer_workbench_core.cpp, tests/gui/test_mgl_editor.cpp, tests/gui/test_composer_workbench.cpp
```

**Structure Decision**: no new file in the product.

## Complexity Tracking

No violations.
