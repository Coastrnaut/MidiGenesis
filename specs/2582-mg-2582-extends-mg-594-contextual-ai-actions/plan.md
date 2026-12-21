# Implementation Plan: Steering and one selection-edits session (MG-2582)

**Branch**: `feat/g-critique-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`edit::Steering` (density, register, contour) is a small value type in a new pure module `generators/steering`. It has one
step that reshapes a track's fresh notes (after the MG-113 engine, before the protection check and the MG-1496 controls)
and one measuring function that compares two versions of a region. `RegenSpec::steering`, `VariantJobSpec::steering`,
`VariantWork::steering` and `ContextActionRequest::steering` carry it; every record writes it only when it is set. The
contextual action dialog gets three lists. `SessionService::addTask` appends one planned task to an active session;
`ContextActionService::create` uses it for the open selection-edits session of the branch. `contextActionSessions` names
the sessions made of contextual actions, and the Create page's `latestOpenSession` prefers any other open session.

## Technical Context

**Language/Version**: C++20, Qt 6 for the dialog | **Dependencies**: MG-113/1059 regeneration, MG-457 variant jobs, MG-359
sessions, MG-454 inbox | **Storage**: existing records; optional members only | **Testing**: `backlog.r8_309.ac01` and
`backlog.r8_309.ac02` (mg_studio_tests, offscreen), existing `core.contextual_actions` | **Constraints**: no network, no
new tool, no randomness beyond the seed | **Performance**: the step is linear in the notes of the region

## Constitution Check

- II Qt-free core: the module and the services are core; only the dialog uses Qt. PASS.
- IV Determinism: same seed and same choices give the same notes; without choices the bytes are unchanged. PASS.
- V Honest verification: the preview shows measured values and "not reached". PASS.
- Human control: candidates wait for approval; the branch is never written. PASS.

## Project Structure

```text
include/midigenesis/generators/steering.h, src/generators/steering.cpp
include/midigenesis/generators/edit.h, src/generators/edit.cpp
include/midigenesis/orchestration/variant_jobs.h, src/orchestration/variants/variant_jobs.cpp
include/midigenesis/orchestration/session_service.h, src/orchestration/session_service.cpp
include/midigenesis/orchestration/contextual_actions.h, src/orchestration/contextual_actions.cpp
src/gui/context_action_dialog.h/.cpp, src/gui/context_ai_actions.cpp, src/gui/composer_tabs.cpp
tools/repo_check/data/ux/capability-map.md
tests/gui/test_context_ai_actions.cpp, tests/qt/CMakeLists.txt
```
