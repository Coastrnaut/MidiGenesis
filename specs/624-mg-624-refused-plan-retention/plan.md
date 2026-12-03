# Implementation Plan: Refused plan retention

**Branch**: `feat/mg-624-refused-plan-retention` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/624-mg-624-refused-plan-retention/spec.md`

## Summary

The MG-593 planner clears the extracted MGL when an attempt is refused, so only reason codes and line:column positions
survive (research F-P1-2, EP-26). The planner will store the last refused reply's extracted MGL as a content-addressed
`draft` blob in the same transaction as the `plan.llm.result` event, referenced by the event's `localOnlyDraft` field.
`history()` returns it beside the reasons. A new person-only `repairRefused()` checks an edited text locally (the same
`checkLlmPlanReply`), stores it the same way in a `plan.llm.repair` event and, when valid, also stores the plan and draft
blobs so the attempt becomes proposed (provenance `personRepaired`). The backup snapshot gains a named exclusion
`local_only_drafts` (draft blobs referenced by an event's `localOnlyDraft` and by no checkpoint) that portable archives
apply by default and local backups do not. The AI song flow's step panel gets "Show refused plan", a dialog with the
reasons, an editable text and "Check again" (local only).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, CMake presets, Qt 6.11 (GUI and SQLite store only)

**Primary Dependencies**: none new; mg_core (orchestration, workspace), mg_workspace_qt (SQLite store), mg_gui

**Storage**: existing tables only (`events`, `blobs` kind `draft`); no schema migration. The exclusion is one constant
SQL statement on the snapshot copy (JSON1 is used already by the store's record checks)

**Testing**: core standalone `refused_plan_check` (mock providers, MemoryWorkspaceStore), Qt test
`test_refused_plan_archive` (real SQLite store, backup and archive), GUI test `test_refused_plan_view` (offscreen)

**Target Platform**: Windows x64

**Project Type**: desktop app + Qt-free core library

**Performance Goals**: one extra blob write per refusal/repair (<= 64 KiB); archive scrub adds one DELETE on the copy

**Constraints**: core Qt/network free; nothing sent by view/check/repair; raw replies never stored; existing archive
manifest format and transcript policy unchanged; existing stored events stay readable (new fields optional)

**Scale/Scope**: llm_song_plan (h/cpp), backup/archive (h/cpp), sqlite_store.cpp snapshot mapping, composer flow note,
gui ai_song_flow (h/cpp) plus a small dialog, real_validation aisong output, tests

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20/MSVC/CMake/Qt only |
| II Local-first, offline, deterministic core | Pass: storage and repair checks in mg_core with no Qt/network; no provider call added |
| III Modular engines, safe optional integrations | Pass: provider seam unchanged; no automatic resend |
| IV Verified MIDI correctness | Pass: no MIDI path touched |
| V Test-first evidence | Pass: red-phase log in `.autonomy/evidence/MG-624/` before implementation |
| VI Honest measurable quality | Pass: repaired plans are marked repaired by the person, never shown as model output |
| VII Provenance, privacy, license | Pass: refused text local-only, excluded from portable archives by default, no credentials stored |
| Studio 2.0 durable workspace | Pass: durable workspace service/store only; saved before display; person-only repair |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/624-mg-624-refused-plan-retention/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/refused-plan.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/llm_song_plan.h, src/orchestration/llm_song_plan.cpp  # keep, read, repair
include/midigenesis/workspace/backup.h, src/workspace/backup.cpp                      # local_only_drafts exclusion
include/midigenesis/workspace/archive.h, src/workspace/archive.cpp                    # archive default: excluded
src/workspace_qt/sqlite_store.cpp                                                     # constant scrub statement
src/composer/ai_song_flow.cpp                                                         # note mentions kept text
src/gui/ai_song_flow.h/.cpp, src/gui/refused_plan_dialog.h/.cpp                       # view + repair in studio
tests/tools/real_validation.cpp                                                        # aisong reports kept text
tests/core_standalone/refused_plan_check.cpp, tests/workspace_qt/test_refused_plan_archive.cpp,
tests/gui/test_refused_plan_view.cpp, tests/round5_refused_plan.cmake
```

**Structure Decision**: existing layout; shared-file edits kept minimal (one include line in tests/CMakeLists.txt, gui
source list if not globbed).

**Divergence note**: predecessor MG-623 is not a code dependency (it was not recorded when this feature was built).
MG-614 (specialist roles) also edits `src/gui/ai_song_flow.cpp` and `tests/CMakeLists.txt`; MG-614 merged first, and
MG-624 adds the refused-plan view (`refusedAttempt`, `checkRepair`, `saveRepair`, the "Show refused plan" button) and one
test include without changing MG-614's specialist staging.

## Complexity Tracking

None.
