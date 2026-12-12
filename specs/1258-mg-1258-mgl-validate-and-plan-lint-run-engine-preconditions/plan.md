# Implementation Plan: MGL validate and plan lint run the engine preconditions

**Branch**: `feat/mg-1258-1280-plan` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1258-mg-1258-mgl-validate-and-plan-lint-run-engine-preconditions/spec.md`

## Summary

The shared plan validation (`mgl::checkPlan`, used by `midigenesis mgl validate`, MCP `mgl.validate` in both hosts,
`studio mgl validate`, `studio plan lint` and the LLM plan check) gains one last stage: when the generator-free preview
passed and its resource estimate is within the compile limits, it runs the strict compile once (seed 1, engine fallback
off, the same base composition) and copies every error diagnostic of that compile into the validation result (preview
diagnostics, merged diagnostics, `preview.ok = false`). `previewCompile` itself stays generator-free. The MCP `mgl.lint`
tool adds the same errors as findings. Design 1 (research.md): reuse the compiler rather than a second, hand-written list
of engine preconditions, so the check can never drift from the compile.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: mg_core (mgl, generators); no Qt in the changed core code

**Storage**: N/A

**Testing**: CTest; new Qt-free check `core.mgl_validate_engine_preconditions` (mg_core_tests), plus the existing MGL,
MCP parity and studio suites as regression

**Target Platform**: Windows x64 (of record), Linux and macOS development builds

**Project Type**: library + CLI + MCP tools

**Performance Goals**: one extra compile per validation of a plan that passed the generator-free stages (milliseconds
for guide-sized plans); bounded by the existing compile limits

**Constraints**: Qt-free core; offline; byte-identical diagnostics for plans whose engines accept their inputs

**Scale/Scope**: 3 source files (editor.cpp checkPlan, mgl_tools.cpp lint, header comment), 1 test program

## Constitution Check

- I Native toolchains: PASS (C++/CMake only).
- II Local-first, offline, deterministic core: PASS (no network; seed 1 fixed; mg_core stays Qt-free).
- III Modular engines: PASS (engines unchanged; the compiler is reused, not duplicated).
- IV Verified MIDI correctness: PASS (no output change for valid plans; strict compile agreement is tested).
- V Test-first: PASS (planted failing plan P019-style, valid twin, patch overlap, guide examples).
- VI Honest quality: PASS (the seed-1 limitation is stated in the spec Assumptions).
- VII Provenance/privacy/licence: PASS (no data leaves; dev plans written in the test).

Post-design re-check: PASS (no new dependency, no new public schema).

## Project Structure

### Documentation (this feature)

```text
specs/1258-mg-1258-mgl-validate-and-plan-lint-run-engine-preconditions/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/validation.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/editor.h        # checkPlan contract comment: the engine stage
src/mgl/editor.cpp                       # checkPlan: engine stage after the preview
src/mcp/tools/mgl_tools.cpp              # mgl.lint: engine-stage errors as findings
tests/mgl/engine_preconditions_check.cpp # core.mgl_validate_engine_preconditions
tests/CMakeLists.txt or tests/core/...   # registration (core test, every preset)
```

**Structure Decision**: change the one shared validation entry point so every surface inherits the stage (MG-831's
single-validation rule); the MCP lint tool, which does not call checkPlan, gets the stage explicitly.

## Complexity Tracking

None.
