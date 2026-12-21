# Implementation Plan: Every MGL guide example lints clean (MG-3792)

**Branch**: `feat/g-mgl-lint` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free check `core.mgl_guide_examples_lint` reads README.md, every page under docs/ except docs/lab, and
`examples/morning_canon.mgl`, extracts every complete plan block, and runs `mgl::checkPlan` and `mgl::lintPlan` with the options
of `mgl validate --lint`: no error, no warning, no skipped rule, at least 10 examples. The same holds for the examples of the
corrected model reference (`mgl::modelReferenceLintClean()`, pin `kModelReferenceLintCleanSha256`). The frozen reference
(`mgl::modelReference()`) must have exactly the listed known warnings. A planted copy of a guide example with an added
overlapping sustained pad must report `lint.band.sustained_overlap` naming both tracks. The guide examples and
`examples/morning_canon.mgl` are corrected; the old song text moves to tests/fixtures/mgl/mg1723/ for the MG-1723 test.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), CMake

**Primary Dependencies**: mg_core (mgl parser, lint)

**Storage**: none

**Testing**: new `core.mgl_guide_examples_lint` (mg_core only, argument: repo root); regression: `core.mgl_validate_engine_preconditions`, `cli.mgl_examples_drift`, `core.mgl_standalone`, `core.songwriter_guide`, `backlog.cap_0264.*` (MG-1723), `daw.smf_roundtrip_metrics_table`

**Target Platform**: Windows x64

**Project Type**: documentation examples + test

**Performance Goals**: under 60 s for all examples (lint probes engines; the existing test timeout is 300 s)

**Constraints**: Qt-free; no rule change; the old reference and every prompt pin unchanged

**Scale/Scope**: about 20 example plans

## Constitution Check

- I Native toolchain: PASS. II Deterministic core, offline: PASS (documents read before linting).
- III Engines unchanged: PASS. IV MIDI unchanged except where an example is corrected (examples are documentation): PASS.
- V Proportionate verification: one feature test plus the reference regressions: PASS.
- VI Honest quality: "clean" means lint-clean only, no musical claim: PASS. VII Provenance: project-written examples: PASS.

Post-design re-check: PASS.

## Project Structure

```text
tests/mgl/guide_examples_lint_check.cpp   # new check, with the frozen list
tests/mgl/CMakeLists.txt                  # core.mgl_guide_examples_lint; MG-1723 tests read the fixture copy
docs/mgl/grammar.md                       # 8 corrected examples
examples/morning_canon.mgl                # corrected
tests/fixtures/mgl/mg1723/morning_canon.mgl  # the old text
src/mgl/examples.cpp, include/midigenesis/mgl/examples.h  # corrected reference with its own pin; old one unchanged
```

## Divergence notes

- Predecessor MG-2591 (same branch) is unrecorded; this feature only reads the lint and changes no file of MG-2591.
