# Implementation Plan: The wizard's sliders change the song

**Branch**: `feat/g-musician-tools` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free function `ai::applyWizardDials(request, complexity, creativity)` next to `requestFromPlan` changes a compose request:
section energies move with Complexity, Creativity sets the two restating options or turns the lead's chord snap off. At 0.5
it returns at once, so the request stays byte-identical. `CompositionWizard::request()` calls it with the slider positions,
and the sliders get tool tips and accessible descriptions.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the wizard

**Primary Dependencies**: `ai::planFromConstraints`, `ai::requestFromPlan`, `gen::ComposeRequest` (reuseTheme,
shareLabelMaterial, roleParams), `gen::composeSong`

**Storage**: none

**Testing**: CTest `backlog.r8_518.ac01` (studio, offscreen): wizard at 10, 50 and 90 on each slider, songs composed and
compared; the default song against the request built without the function

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: none beyond today's compose

**Constraints**: mg_core links no Qt; defaults byte-identical; the model path unchanged; no generator change

**Scale/Scope**: one function, one call, two tool tips

## Constitution Check

- **I Native toolchains**: PASS. **II Local-first, deterministic core**: same seed and sliders give the same song. PASS.
- **III Modular engines**: only the request changes; engines are untouched. PASS.
- **IV MIDI correctness**: energies are kept within 0..1. PASS.
- **V Proportionate, honest verification**: default byte identity and a planted revert. PASS.
- **VI No unsupported claims**: the effect is stated as note count and repetition, not as quality. PASS.
- **VII Provenance and privacy**: offline. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/ai/ai.h, src/ai/ai.cpp     # applyWizardDials
src/gui/panels.cpp                              # request() uses it; slider descriptions
tests/gui/test_wizard_dials.cpp, tests/qt/CMakeLists.txt   # backlog.r8_518.ac01
```

**Structure Decision**: the request is changed where the wizard builds it; composeSong and the engines stay as they are.
