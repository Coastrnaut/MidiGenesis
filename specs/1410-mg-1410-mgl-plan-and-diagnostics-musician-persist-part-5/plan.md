# Implementation Plan: MGL loader version migration (MG-1410)

**Branch**: `feat/r7-g047-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test-only residual of AC-5. One Qt-free check program proves the MG-156 migration path: version 1 plans load
unchanged today, a synthetic version 1 to 2 step keeps every written note, and unknown versions are refused with the
supported versions named. No product code changes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core only (src/mgl parser, ast_json, format)
**Storage**: reads tests/fixtures/mgl/patch/patches.mgl (unchanged)
**Testing**: CTest `mgl.load.version_migration` (PASS_REGULAR_EXPRESSION "mgl_version_migration_mg1410_check: OK")
**Target Platform**: Windows x64 (also Linux/macOS dev)
**Project Type**: library test
**Performance Goals**: under 5 s
**Constraints**: Qt-free, offline, no product change, codes and messages byte-identical
**Scale/Scope**: one source file, one CMake registration

## Constitution Check

- Qt-free core: the test links mg_core only. PASS.
- Offline default: no network. PASS.
- Preserve fixtures and hashes: the fixture is read, never written. PASS.
- Spec Kit for MG ids: this folder. PASS.
- Product-facing names (diagnostic codes, test name) are stated in the spec. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/1410-mg-1410-mgl-plan-and-diagnostics-musician-persist-part-5/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, contracts/version-refusals.md, tasks.md
tests/core_standalone/mgl_version_migration_mg1410_check.cpp   (new)
tests/mgl/CMakeLists.txt                                        (registration appended)
```

**Structure Decision**: the check sits beside the other MGL standalone checks; registration in tests/mgl so the MGL
suite picks it up. A new PASS_REGULAR_EXPRESSION test with a new driver needs an honesty-reasons entry if
`mg_repo_check test-honesty` asks for one, and a core-step-dropped row if the gate core filter drops it.

## Complexity Tracking

None.
