# Implementation Plan: Preview a fix before it is applied, and name what a repair must keep

**Branch**: `feat/g-critique-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2708-mg-2708-extends-mg-750-machine-applicable-fixes-for-the-most-frequen/spec.md`

## Summary

One core function applies an offered fix to a copy of the plan text, checks and compiles both texts, and reports the difference: lines,
problems, metre, locks and notes. The command line and the plan editor print the same report. A second core function turns the problems
of a plan into typed counterexamples and a keep list. The offline repair command and the planner's repair turn add that block only when
asked. Four small tests separate the four properties that larger tests prove together today.

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets; Qt 6 for the editor button only

**Primary Dependencies**: none new

**Storage**: none; nothing is written

**Testing**: CTest `mgl.fix_preview`, `cli.mgl_fix_preview`, `gui.mgl_fix_preview`, `mgl.repair_counterexamples`,
`cli.studio_mgl_repair_counterexamples`, `mgl.fix_safety`, `mgl.fix_old_errors_unchanged`, `mgl.fix_corpus_unharmed`,
`mgl.fix_formatter_shrink`

**Target Platform**: every platform of the core and the studio

**Project Type**: library, command line and desktop

**Performance Goals**: at most two checks and two compiles of the plan per preview

**Constraints**: the plan, the song and all output without the new options stay byte-identical; offline; core without Qt

**Scale/Scope**: 2 new core files pairs, 1 command, 1 option, 1 planner option, 1 button

## Constitution Check

- I Native toolchains: C++20, CMake, Qt only in the studio. Pass.
- II Local, offline, deterministic core: scripted answers only; same plan, song and seed give the same report. Pass.
- III Modular engines: the preview lives with the lock check in the orchestration part of the core; the counterexamples live with MGL. Pass.
- V Proportionate, honest verification: a planted fault per claim; "not known" is reported as such. Pass.
- VI No unsupported claims: no statement that counterexamples help a model. Pass.
- Human control: a preview applies nothing; Apply fix stays a separate step with Undo. Pass.
- After the design: unchanged, pass.

## Project Structure

```text
include/midigenesis/mgl/counterexamples.h, src/mgl/counterexamples.cpp            types, statements, keep list, text and JSON
include/midigenesis/orchestration/fix_preview.h, src/orchestration/fix_preview.cpp   the preview, its text and JSON
src/cli/mgl_cli.cpp                      mgl fix-preview
src/cli/studio/studio_mgl.cpp            mgl repair --counterexamples
include/midigenesis/orchestration/llm_song_plan.h, src/orchestration/llm_song_plan.cpp   planner option, off by default
src/gui/mgl_editor.{h,cpp}               the button Preview fix
tests/mgl/fix_preview_check.cpp, tests/mgl/repair_counterexamples_check.cpp, tests/mgl/fix_separate_checks.cpp
tests/mgl/fix_preview_cli.cmake, tests/gui/test_mgl_editor.cpp
docs/mgl/README.md, docs/cli/README.md, the control catalogues of the studio
```

**Structure Decision**: the preview needs the lock check that guards saving, which belongs to orchestration, so the preview is there and
not in MGL. The counterexamples need only MGL.

## Complexity Tracking

No constitution violation.
