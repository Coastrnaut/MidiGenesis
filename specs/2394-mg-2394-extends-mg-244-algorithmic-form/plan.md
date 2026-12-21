# Implementation Plan: Form-template preview names what the song keeps (MG-2394)

**Branch**: `feat/g-mgl-extends` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`arrange::adaptToTemplate` already copies the song (metadata, key at bar 1, starting tempo, metre, track programs) into
the alternative. It now also records those kept values in a `KeptFeatures` member of `TemplateAdaptation`, and
`TemplateAdaptation::text()` prints them as the line "Kept from the song: preset P, key K, tempo T BPM, metre N/D,
instruments of M tracks" right after the first line. The arrangement template panel shows `text()` unchanged, so it
shows the line too.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core arrange (templates), generators (template catalogue)
**Storage**: none | **Testing**: new `tests/core_standalone/mg2394_template_keeps_preset_check.cpp`, test
`backlog.r8_121.ac01` (mg_core_tests driver, PASS_REGULAR_EXPRESSION); existing `arrangement_templates_check` and the
panel's Qt test keep passing.
**Target Platform**: Windows x64 of record; Linux/macOS CI | **Project Type**: library + GUI
**Constraints**: Qt-free core; deterministic; existing preview lines unchanged | **Scale/Scope**: 2 source files, 1 test

## Constitution Check

- II Deterministic Qt-free core: values read from the song; no I/O. PASS.
- Studio 2.0 human control: the preview stays a display; locks and storing unchanged. PASS.
- V Proportionate verification: one planted test over the five MG-244 form templates with a planted-revert failure. PASS.
Post-design: PASS.

## Project Structure

```text
include/midigenesis/arrange/templates.h   # KeptFeatures; TemplateAdaptation::kept
src/arrange/templates.cpp                 # fill kept in adaptToTemplate; kept line in text()
tests/core_standalone/mg2394_template_keeps_preset_check.cpp
tests/core/CMakeLists.txt                 # backlog.r8_121.ac01
```

## Complexity Tracking

None.
