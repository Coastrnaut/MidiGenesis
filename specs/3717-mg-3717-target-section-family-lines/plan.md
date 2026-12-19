# Implementation Plan: target check and target score name the section where a low family is lowest

**Branch**: `feat/mg-3716-3718-v4-gates` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3717-mg-3717-target-section-family-lines/spec.md`

## Summary

Each song in a check or score report is cut into section excerpts (the parent's map in a check, the song's own map in a
score). Each excerpt is scored with the same metric values and graded term scores as the whole song, giving six family
scores per section (`section_families`). For every scored family below the threshold, the lowest section (earliest on
ties) and its short terms become a `low_sections` entry and, for V4 or the scored song, one text line.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core analysis (metric registry, v4 target); no Qt

**Storage**: N/A (report fields only)

**Testing**: CTest `cli.target_section_lines` (CMake script on the MG-3716 gate-matching fixtures with the shipped
synthetic RnB rules, threshold raised by the test); regression `cli.fault_check`, `analysis.fault_*`

**Target Platform**: Windows x64 of record; Linux and macOS development platforms

**Project Type**: library + CLI

**Performance Goals**: one metric pass per section and song; a check on a 10-section song stays within a few seconds

**Constraints**: Qt-free core; deterministic bytes; CHART, gates, verdict and exit codes unchanged; existing report fields
unchanged (new keys only)

**Scale/Scope**: 2 source files, 1 test script, 1 CMake registration, 1 doc paragraph

## Constitution Check

- I. Native toolchains: C++/CMake. Pass.
- II. Local-first, deterministic: no I/O added; fixed section and family order. Pass.
- III. Modular engines: inside `mg::analysis::target`. Pass.
- IV. Verified MIDI correctness: excerpts keep tempo, metre and chords of the section. Pass.
- V. Proportionate verification: CLI test plus the 165-parent rescore (CHART unchanged). Pass.
- VI. Honest quality claims: lines are locations only, never a score or gate (spec Assumptions). Pass.
- VII. Provenance: synthetic fixtures and rules. Pass.

Post-design re-check: unchanged, all pass.

## Project Structure

```text
specs/3717-mg-3717-target-section-family-lines/  spec, plan, research, data-model, contracts/report-lines.md, quickstart, checklists, tasks
src/analysis/v4_target.cpp      sectionExcerpt, sectionFamilies, lowSections; songJson gains section_families, low_sections
src/cli/target_cli.cpp          printText prints the family lines
tests/cli/target_section_lines.cmake, tests/cli/CMakeLists.txt
docs/cli/README.md
```

**Structure Decision**: extend the existing module; no new public header entry (report JSON is the contract).
