# Implementation Plan: A rejected proposal stays rejected at every door

**Branch**: `feat/mg-4887-4889-mcp-true-music` (MG-4888) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4888-mg-4888-rejected-stays-rejected/spec.md`

## Summary

The command line writes the window's rejection record beside its own, in one transaction. The one check before every promotion,
the rejection fold of the window and the fold of the proposal list each read both kinds of record. No door gets a check of
its own: all of them already go through the shared check.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for the Linux and macOS CI)

**Primary Dependencies**: mg_core (`src/workspace`, `src/orchestration`), mg_studio_cli (`src/cli/studio`), Qt 6 Widgets for the
window (`src/gui/document.cpp`)

**Storage**: append-only events of the song workspace; no new kind of record and no migration

**Testing**: CTest: one Qt-free check in memory, one offscreen test on real song folders (window, both command lines, the
assistant's tool); existing `cli.r6_roles_*`, `backlog.cap_0436.*`, `core.candidate_rejection*`, `backlog.mg4112.*`

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio plus Qt-free core library

**Performance Goals**: no measurable change; the same reads as before

**Constraints**: mg_core stays Qt-free; offline; older song folders are read as they are

**Scale/Scope**: 5 source files, 2 new test files

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, deterministic core | no network; no Qt in the core parts | pass |
| III Safe optional integrations | no provider is touched | pass |
| IV Verified MIDI correctness | no note changes | pass |
| V Proportionate verification | one plant per acceptance group, each turning a named test red | pass |
| VI Honest quality | the list stops saying "staged" for a rejected proposal | pass |
| VII Provenance and privacy | the record holds ids, hashes and the person's reason, as the window's does | pass |
| Studio 2.0 | the person's decision is kept, the music too; withdrawing stays possible | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001 | `src/cli/studio/studio_proposals.cpp` `appendProposalEvent`; payload from `orch::rejectionPayload` (new, `candidate_rejection.h`, also used by the window's two writers) | for a rejection, append `candidate.rejected` first and `studio.proposal.rejected` second in the same transaction, same time |
| FR-002, FR-003 | `src/workspace/storage_budget.cpp` `refuseRejectedCandidate`; constant `kStudioProposalRejectedEvent` in `storage_budget.h` | `studio.proposal.rejected` is a rejection too; the newest of the three kinds decides |
| FR-004 | `loadProposals` | `candidate.rejected` on a staged proposal → rejected with reason and time; `candidate.reinstated` on a rejected one → the staged record again, with the time of the withdrawal; accepted is final |
| FR-005 | `currentlyRejectedCandidates` and `foldFor` in `src/orchestration/candidates/candidate_rejection.cpp` | both read the older record; a second record of the same rejection adds no second entry to the history |
| FR-006 | `StudioDocument::recordProposalAccepted` in `src/gui/document.cpp` | the newest decision counts; a withdrawn rejection no longer stops the accepted record |
| FR-007 | the shared check | reads one kind more, none fewer |

## Project Structure

### Documentation (this feature)

```text
specs/4888-mg-4888-rejected-stays-rejected/
├── plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/rejection-records.md
└── checklists/requirements.md, promotion-safety.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/storage_budget.h, src/workspace/storage_budget.cpp
include/midigenesis/orchestration/candidate_rejection.h, src/orchestration/candidates/candidate_rejection.cpp
src/cli/studio/studio_proposal_records.h, src/cli/studio/studio_proposals.cpp
src/gui/document.cpp
tests/core_standalone/rejected_proposal_records_check.cpp, tests/candidate_decisions.cmake
tests/gui/test_mg4888_rejected_everywhere.cpp, tests/qt/CMakeLists.txt
```

**Structure Decision**: existing modules; two new test files.

## Plants (kept outside the repository)

| Plant | Puts back | Test that turns red |
|---|---|---|
| P1 | the command writes only its own record and the check reads only the window's | `backlog.mg_4888.ac01_rejected_by_command` |
| P2 | the check ignores the older record | `backlog.mg_4888.ac01_older_record` and `core.rejected_proposal_records` |
| P3 | the proposal list ignores the window's record | `backlog.mg_4888.ac02_rejected_in_window` |

## Complexity Tracking

No violations.
