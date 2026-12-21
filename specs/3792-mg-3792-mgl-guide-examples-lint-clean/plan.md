# Implementation Plan: Every MGL guide example lints clean (MG-3792)

**Branch**: `feat/g-mgl-lint` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free check `core.mgl_guide_examples_lint` reads `docs/mgl/README.md`, `docs/mgl/grammar.md`, the generated model
reference and `examples/morning_canon.mgl`, extracts every complete `mgl` block (starts with `MGL 1`, the same extraction as
`core.mgl_validate_engine_preconditions`), and lints each with `mgl::lintPlan`: 0 findings and 0 skipped rules required,
at least 10 examples. It also lints a planted copy of a clean example with an added overlapping sustained pad and expects
`lint.band.sustained_overlap` naming both tracks. Examples that are not clean are corrected in their source; if a model
reference example (`src/mgl/examples.cpp`) changes, `kModelReferenceSha256` is re-pinned with a note and the generated
reference is regenerated (`midigenesis mgl examples --out`).

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), CMake

**Primary Dependencies**: mg_core (mgl parser, lint)

**Storage**: none

**Testing**: new `core.mgl_guide_examples_lint` (mg_core only, argument: repo root); regression: `core.mgl_validate_engine_preconditions`, `cli.mgl_examples_drift`, `core.mgl_standalone`, `core.songwriter_guide` when the reference changes

**Target Platform**: Windows x64

**Project Type**: documentation examples + test

**Performance Goals**: under 60 s for all examples (lint probes engines; the existing test timeout is 300 s)

**Constraints**: Qt-free; no rule change; reference changes versioned; composed prompt pins unchanged

**Scale/Scope**: about 20 example plans

## Constitution Check

- I Native toolchain: PASS. II Deterministic core, offline: PASS (documents read before linting).
- III Engines unchanged: PASS. IV MIDI unchanged except where an example is corrected (examples are documentation): PASS.
- V Proportionate verification: one feature test plus the reference regressions: PASS.
- VI Honest quality: "clean" means lint-clean only, no musical claim: PASS. VII Provenance: project-written examples: PASS.

Post-design re-check: PASS.

## Project Structure

```text
tests/mgl/guide_examples_lint_check.cpp   # new check
tests/mgl/CMakeLists.txt                  # core.mgl_guide_examples_lint
docs/mgl/README.md, docs/mgl/grammar.md   # corrected examples (only if not clean)
src/mgl/examples.cpp, include/midigenesis/mgl/examples.h, tests/resources/generated/reference/mgl/model-reference.md
                                          # only if a reference example is not clean (re-pin with note)
```

## Divergence notes

- Predecessor MG-2591 (same branch) is unrecorded; this feature only reads the lint and changes no file of MG-2591.
