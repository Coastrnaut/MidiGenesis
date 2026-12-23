# Implementation Plan: Set and see private marks (MG-4341)

**Branch**: `spec/mg-4303-private-marks` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4341-mg-4341-private-window-cli/spec.md`

Shared documents, not repeated here: [research](../4303-mg-4303-private-marks/research.md), [data model](../4303-mg-4303-private-marks/data-model.md),
[marks](../4303-mg-4303-private-marks/contracts/private-marks.md), [send gate](../4303-mg-4303-private-marks/contracts/send-gate.md),
[tests and planted faults](../4303-mg-4303-private-marks/contracts/route-tests.md), [the person's way](../4303-mg-4303-private-marks/quickstart.md).

## Summary

One panel lists, sets, settles and removes marks. Signs in words appear in the track list, section list and note view. One small line shows the present state at
each AI place. The command line gets `studio private`. Who runs a command is known from MG-1226; an assistant's session can add but not remove.

## Technical Context

As in the [plan of MG-4303](../4303-mg-4303-private-marks/plan.md): C++20, Qt 6 for window and provider chain, CTest, no new dependency, no database table. Window tests run offscreen.

## Constitution Check

Checked before and after the design; no violation. I and II: no new toolchain, core parts without Qt or network. III and VII: less leaves the program, and a
refusal starts nothing else. IV: MIDI bytes don't change. V: each test has a planted fault with a named log, stand-in providers only. VI: public texts change with
MG-4342 in the same batch.

## Project Structure

| File | Change |
|---|---|
| `src/gui/private_marks_panel.h`, `.cpp` | the panel, the question at removal, earlier sends |
| `src/gui/private_line.h`, `.cpp` | the line before a send |
| `src/gui/track_manager_panel.cpp`, `section_edit_panel.cpp`, `pianoroll_accessible.cpp` | signs in words |
| `src/gui/ai_verb_panel.cpp`, `context_action_dialog.cpp`, `composer_session.cpp` and the other AI places | show the line |
| `src/gui/document.cpp`, `studio_shell.cpp`, `src/shell/*` | set and remove as one step; place of the panel; list of actions |
| `src/cli/studio/studio_private.cpp`, `studio_catalog.cpp`, `studio_sources.cmake` | the commands |
| `tests/gui/test_private_marks_panel.cpp`, `test_private_line.cpp`, `tests/cli/studio/private_marks_cli_check.cpp` | tests |

## Complexity Tracking

Nothing to justify.
