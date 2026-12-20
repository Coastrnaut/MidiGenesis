# Implementation Plan: Candidate chooser interactions (MG-1456, CAP-0135)

**Branch**: `feat/g-candidate-chooser` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Four additions over existing services, no contract changes: the candidate browser shows a given diverse archive in its
own order and auditions entries read-only, and offers a generation request when it has no candidates; the approval
inbox lists recovered candidates apart and promotes one only on the person's action to a new draft branch; a Qt-free
core function stages a REGISTER fix for a band overlap finding as a compiled plan on its own draft branch.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang) · **Primary Dependencies**: mg_core (orchestration, workspace, mgl read
only), Qt 6 Widgets for the panels · **Storage**: the workspace store through WorkspaceService · **Testing**: CTest,
core standalone check, Qt Test offscreen · **Target Platform**: Windows x64 (record), Linux, macOS ·
**Performance Goals**: interactive (a lint and at most 11 compiles per staged fix) · **Constraints**: mg_core Qt-free,
no network, no src/mgl edits (slot 8), no piano roll, no src/ai/factory · **Scale/Scope**: one song, archives of at
most a few dozen entries.

## Constitution Check

- I Native toolchains: CMake targets only, globbed sources. PASS.
- II Local-first, deterministic core: register_fix is Qt-free, deterministic (fixed try order, seed 1). PASS.
- III Modular, safe integrations: no provider contact; generation is only requested from the host. PASS.
- IV Verified MIDI correctness: the fix compiles through the existing compilePlan; locks kept by the compiler. PASS.
- V Proportionate verification: one test per acceptance criterion, planted fixtures. PASS.
- VI No unsupported claims: the fix claims only "no band overlap finding", nothing about quality. PASS.
- VII Provenance/privacy: promotions and fixes are recorded as the person; no copied music. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/orchestration/approval_inbox.h   # ApprovalInbox::recovered, RecoveredPromotion, promoteRecovered
src/orchestration/approval_inbox.cpp
include/midigenesis/orchestration/register_fix.h     # new: StagedRegisterFix, stageRegisterFix
src/orchestration/register_fix.cpp                   # new
src/gui/candidate_browser_panel.{h,cpp}              # archive view, audition, empty-state generation action
src/gui/approval_inbox_panel.{h,cpp}                 # recovered list and Promote button
tests/core_standalone/register_fix_check.cpp         # core.findings.stage_register_fix
tests/gui/test_candidate_browser_panel.cpp           # archiveOrder, emptyStartsGeneration
tests/gui/test_approval_inbox_panel.cpp              # recoveredSeparate
tests/candidate_comparison.cmake, tests/qt/CMakeLists.txt  # test registration
```

**Structure Decision**: extend the existing panels and the inbox service; one new core file for the register fix in
orchestration (it orchestrates mgl, workspace and plan bridge; mgl itself is untouched).

## Complexity Tracking

None.
