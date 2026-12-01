# Implementation Plan: MG-447 Natural-language brief

**Branch**: `447-mg-447-natural-language-brief` (worktree branch `worktree-agent-a7f26377967751399`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

New Qt-free module `composer` (mg_core; `include/midigenesis/composer/`, `src/composer/`, namespace `mg::composer`) for
the AI composer workspace phase. `brief.h` defines `SongBrief` (prompt plus optional genre, mood, tempo, meter,
duration, instruments, constraints), the strict versioned text form `mg.composer.brief/1` (canonical, sorted keys,
exact round trip), range validation with field-specific issues, the conversion to the lead composer's
`orch::CompositionBrief` (MG-203), and the save-before-dispatch gate `saveForDispatch()`: it validates, refuses artist
references (MG-249 `orch::artistReference`), stores the canonical text under draft key `composer.brief` through a
caller-supplied saver (the workspace checkpoint), re-reads the stored draft and only then returns a `BriefTicket`
(text, SHA-256, branch, checkpoint id). Typing only marks the draft dirty (`CheckpointScheduler::setDraft` /
`StudioDocument::setDraftDirty`), which never dispatches. The Qt `BriefPanel` (undocked, `src/gui/brief_panel.*`) edits
the brief, keeps it in the workspace drafts and emits `planRequested(ticket)` only after a successful save.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-328 `DraftBundle`/`saveDraft`/`latestDrafts`; MG-343 `CheckpointScheduler`
(`setDraft`, `stage`); `StudioDocument::saveDraft`/`setDraftDirty`/`draft`; MG-203 `CompositionBrief`; MG-249
`artistReference`; `gen::genrePresets()` (genre ids); `sha256Hex`; `Json`.

**Storage**: no schema change: the brief is one key of the checkpoint draft bundle of the branch (existing
`checkpoints.draft_hash` blobs). No credentials: key-shaped text (`sk-`-prefixed tokens) refused.

**Testing**: `core.composer_brief` (Qt-free): validation table, round trip and canonical form, refusal of unknown
schema/fields/types, conversion oracle, artist refusal, 1,000 scheduler edits with a counting dispatcher (0 dispatches,
0 checkpoints until tick/stage), saveForDispatch on the in-memory workspace (ticket hash = SHA-256 of the stored draft;
dispatcher callback observes the stored draft equal to the ticket text), read-only store / failing saver / invalid
brief give no ticket and no dispatch, reopen restores. `test_brief_panel` (Qt, offscreen, real SQLite workspace in a
temporary folder): keyClicks typing produces 0 `planRequested` and unchanged transport counters; Plan song stores first
(slot re-reads the workspace and finds the identical draft); legacy mode and read-only refuse; reopen restores every
field; accessible names on every control.

**Target Platform**: Windows x64. **Project Type**: core module + Qt widget.

**Performance Goals**: validation and canonical dump are linear in brief size (<= 16 KiB prompt + bounded lists).

**Constraints**: core module never includes Qt or network headers (architecture rule extended to `src/composer` and
`include/midigenesis/composer`); no provider call anywhere; the panel holds no provider handle.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake presets only. |
| II Qt-free offline core | Pass: `composer` is an mg_core module; dependency rules list it in the core layer. |
| III Modular engines | Pass: reuses drafts, checkpoints, lead composer brief; no new storage path. |
| IV MIDI correctness | N/A (no MIDI change). |
| V Test-first | Pass: red-phase log before implementation. |
| VI Honest quality | Pass: no musical claims; no provider evidence claimed. |
| VII Provenance/privacy | Pass: S800 registered; brief stays local; no secrets. |
| Studio 2.0 | Pass: prompt saved before any request; one durable workspace path (checkpoint drafts); no auto network. |

Post-design re-check: pass.

## Project Structure

```text
specs/447-mg-447-natural-language-brief/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/brief.md
include/midigenesis/composer/brief.h, src/composer/brief.cpp
src/CMakeLists.txt (module list + composer), docs/architecture/dependency-rules.json (core paths)
src/gui/brief_panel.{h,cpp}
tests/composer.cmake (new, included from tests/CMakeLists.txt), tests/core_standalone/composer_brief_check.cpp
tests/gui/test_brief_panel.cpp
docs/round3/research/mg-447-natural-language-brief.md, sources S800
```

## Thread and transaction boundaries

UI thread only. Edits: in-memory overlay (scheduler), no transaction. Plan song: one checkpoint write (the service's
single store transaction via `saveDraft`/`stage`), then one read transaction to re-read the stored bundle, then the
dispatcher callback; the dispatcher runs after both transactions are closed. Nothing is dispatched inside a
transaction.

## Complexity Tracking

No violations. A new mg_core module (one line in the module list and the dependency rules) keeps the 20 composer-phase
features out of the shell files edited by MG-402..406.
