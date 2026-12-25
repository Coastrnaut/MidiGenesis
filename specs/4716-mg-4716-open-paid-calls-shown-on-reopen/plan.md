# Implementation Plan: Open paid Claude API calls are shown when the studio reopens

**Branch**: `spec/high-4716-4717` (ledger id MG-4716) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4716-mg-4716-open-paid-calls-shown-on-reopen/spec.md`

## Summary

Three wiring gaps of MG-3655 close: (1) when a song opens, the studio reads that project's open Claude API call records with
`openCalls` (`src/ai/api_verb_route.cpp:117-138`) and shows them in one message box, sending nothing; (2) the arm pooling
check `checkArmsNotPooled` (`:94-108`) runs in the one product reader that reads studio call records as one set,
`studio proof-d record` (`src/cli/studio/studio_proof_d.cpp:80-110`); (3) each project books in its own journal
`claude-api/projects/<key>/budget-journal.jsonl`, the shared `claude-api/budget-journal.jsonl` (`api_verb_route.cpp:333`) is
kept, and the cost limit keeps covering all journals together.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 Widgets for the notice

**Primary Dependencies**: `mg::ai::apiroute` (mg_core, Qt-free), `BudgetJournal` (`include/midigenesis/ai/budget_journal.h:96-125`,
`JournalReadOut` totals :54-70), studio `StudioAiConnection` (`src/gui/ai_connection.cpp:1225-1252`)

**Storage**: JSON-lines files under the studio's AI data folder `claude-api/` (`ai_connection.cpp:1241-1242`)

**Testing**: `core.api_verb_route` (`tests/core/CMakeLists.txt:2533-2546`, `tests/ai/budget/api_verb_route_check.cpp`) for the
Qt-free parts; `test_api_verb_route` (offscreen, `tests/gui/test_api_verb_route.cpp`, registered from `tests/qt/CMakeLists.txt:618`)
for the reopen notice; a studio CLI test for proof-d's pooling refusal

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: desktop app + Qt-free core

**Performance Goals**: the open-call read adds under 50 ms to opening a song with 1,000 call lines (one file read)

**Constraints**: zero sends and zero writes at opening (FR-003); never resend (constitution III); Qt-free core for the reader,
journal and limit logic; the shared journal is never deleted, moved, split or copied (FR-007)

**Scale/Scope**: about 5 source files, 3 test files

## Constitution Check

| Principle | Check | Result |
|-----------|-------|--------|
| II Offline core | Reader and journal logic stay in mg_core, no Qt, no network | Pass |
| III Safe integrations | "reopening a project never contacts a provider by itself", "uncertain requests are never resent automatically": the notice only reads | Pass |
| V Proportionate verification | Planted records, mock provider, offscreen studio | Pass |
| VI Honest claims | Arms never pooled | Pass |
| VII Privacy | No request text or key in records or notice (record has none, MG-3655 FR-008) | Pass |

Post-design re-check: Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4716-mg-4716-open-paid-calls-shown-on-reopen/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/reopen-notice-and-journals.md
├── checklists/requirements.md, checklists/money.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/api_verb_route.h     # OpenCall gains worstMicros and mock; openCallsOf(folder, projectId); limit helpers
src/ai/api_verb_route.cpp                   # per-project journal; studio-wide limit over all journals; folder lock
src/gui/ai_connection.cpp                   # one function for the claude-api folder (today inline at :1241-1242)
src/gui/mainwindow.cpp (song-open path)     # the notice after the song has opened
src/cli/studio/studio_proof_d.cpp           # checkArmsNotPooled before the schema check (:110)
tests/ai/budget/api_verb_route_check.cpp    # journal migration, limit over all journals, openCallsOf
tests/gui/test_api_verb_route.cpp           # planted open call, reopen offscreen, notice text, 0 sends
```

**Structure Decision**: Qt-free logic in `api_verb_route`; the GUI only reads and shows.

## Design

1. **Open calls of one song**: `openCallsOf(folder, projectId)` reads only `projects/<projectKey(projectId)>/calls.jsonl`
   (same parsing as `openCalls`, `api_verb_route.cpp:117-138`), returns each open call with `worstMicros` (from the open
   line's `worst_micros`, written at :236) and `mock`, plus a count of unreadable lines. `openCalls` stays for its tests.
2. **The notice**: after a song finishes opening (writable or read-only; the same point where MG-833's recovery has run,
   `src/gui/document.cpp:1625-1634`), the main window calls `openCallsOf(verbApiFolder(), songId)`; if not empty, one
   `QMessageBox` with an OK button lists up to 20 calls (time, model, key label, reserved amount, "mock" for mock calls), then
   "and N more", and the fixed sentences of the contract. No route is built, no provider is touched, nothing is written.
   `verbApiFolder()` is the folder rule now inline at `ai_connection.cpp:1241-1242`, moved into one function both use. The
   project id is the workspace id (`ai_verb_panel.cpp:628`), or "studio-song" (`api_verb_transport.cpp:41-44`). The count is
   offered to MG-4666's status indicator through a getter when that lands (no dependency now).
3. **Pooling check**: `studio proof-d record` runs `checkArmsNotPooled(calls)` first (`studio_proof_d.cpp:80`, before :110), so
   an API record in the Claude Code file is refused `gen.arms_mixed` naming both arms. Readers reviewed and not pooling (lists,
   one record per line with its own label): the earlier-sends list (`src/workspace/private_present.cpp:155-180`), the new notice,
   `openCalls`, `nextCallNumber` and the resend check inside the route (API records only). See research.md R2.
4. **Per-project journal**: `send` books in `projectDir(projectId) / "budget-journal.jsonl"` (replacing `o_.folder /
   "budget-journal.jsonl"` at :333). Before reserving, under a folder lock `claude-api/limit.lock` (held for the read and the
   reservation), the route adds settled + held + reserved of the shared journal and of every other project journal, and passes
   `cap - others` as `potCapMicros` (clamped at 0), so the limit stays studio-wide (FR-008). The shared journal is opened read
   only for totals; a late close of a call whose reservation lives there settles it there (the only write, FR-007). The open line
   records which journal holds its reservation (`journal: "project"` or absent = shared, for old lines).
5. **Never resend**: no code path added here sends; the existing resend door (MG-1364) is unchanged.

## Complexity Tracking

| Addition | Why needed | Simpler alternative rejected because |
|----------|------------|--------------------------------------|
| Folder lock across journals | the studio-wide limit reads several journals before one reservation | without it two studio windows could both pass the limit |
