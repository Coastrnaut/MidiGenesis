# Implementation Plan: Report of a scoped edit (MG-3022)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two reporting variants beside the MG-1059/1060 acceptance calls in src/workspace/scoped_accept.cpp:
`acceptScopedProposalReported(service, proposal, branch, caller)` and `acceptFromSetReported(service, set, id, branch,
caller)`. Each reads the branch head (`service.snapshot(branch)`) before, calls the existing `acceptScopedProposal` /
`acceptFromSet` unchanged, reads the head after, and returns a `ScopedEditReport`: intended notes from
`changedNoteIds(proposal.base, proposal.result)` split by `outOfScopeNoteIds(…, scope)` into in-scope (intended) and outside,
actual notes from `changedNoteIds(before.score, after.score)` on success, and the refusal, head ids and content hashes on
refusal. The develop-idea panel showing the report is the split MG-3022-gui.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `acceptScopedProposal`, `acceptFromSet`, `scopedChangeRequest` (scoped_accept.h); `changedNoteIds`, `outOfScopeNoteIds`, `describeNoteIds`, `kMaxListedNoteIds` (scope_check.h); `edit::ScopedProposal`, `edit::ProposalSet` (generators/edit.h); `WorkspaceService::snapshot` (service.h)

**Storage**: none added; the commit itself is the existing one

**Testing**: CTest; new Qt-free program `scoped_edit_report_check` registered in tests/regen_scope.cmake beside `regen_scope_core_check`

**Target Platform**: Windows x64 record; Linux and macOS build

**Project Type**: mg_core library

**Performance Goals**: two head reads and three note-id diffs per acceptance

**Constraints**: Qt-free; the existing functions, their results and refusal codes stay byte-identical; nothing is stored; nothing is retried

**Scale/Scope**: header and source edits in one module, one test program with three tests

## Constitution Check

- I/II: plain C++20 in mg_core, no Qt, no network, sorted id lists. PASS.
- III: no provider. PASS.
- V/VI: planted false reports are rejected; "prior score kept" only from equal ids and hashes, never assumed. PASS.
- Studio 2.0: the single commit path is unchanged (atomic validated commit, stale and lock refusals); no competing score; no stored field. PASS.

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/workspace/scoped_accept.h   # ScopedEditReport, scopedEditReportJson, the two *Reported variants
src/workspace/scoped_accept.cpp                 # implementation (no change to the existing two functions)
tests/core_standalone/scoped_edit_report_check.cpp
tests/regen_scope.cmake                         # backlog.mg_3022.* registration
```

## Splits

- **MG-3022-gui** (studio window slot): src/gui/develop_idea_panel.cpp calls `acceptFromSetReported` and shows the report (intended vs actual, refusal, prior score kept).

## Complexity Tracking

None.
