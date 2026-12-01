# Implementation Plan: MG-450 Prompt history

**Branch**: `450-mg-450-prompt-history` (worktree branch `worktree-agent-a7f26377967751399`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Additive workspace schema migration `0008_prompt_history.sql` (schema 8, pinned SHA-256) with table `prompt_history`
(seq, branch_id, revision_id, source, prompt_text, brief_json, created_at, erased_at; erased rows must have empty text).
Storage port (`include/midigenesis/workspace/store.h`): `PromptRecord`, `StoreReader::promptHistory()` /
`promptEntry(seq)` and `StoreTransaction::insertPrompt()` / `erasePrompt(seq, at)` as non-pure virtuals (default
`ws.store.unsupported`) implemented by `MemoryWorkspaceStore`, `SqliteWorkspaceStore` (overwrite then clear, with
secure_delete on) and forwarded by `HealthGuardedStore`. Qt-free `include/midigenesis/composer/prompt_history.h`:
`recordPrompt()` (validates the brief with MG-447 rules, stores one entry with the branch head in one transaction;
bound 5,000 entries; `composer.history.full`), `listPrompts()`, `searchPrompts()` (ASCII case-insensitive substring over
description, genre, mood, instruments and constraints; erased entries never match), `reusePrompt()` (returns the stored
brief; refuses erased/unreadable), `erasePrompt()` (person only; refuses unknown/erased/read-only; returns the copies
notice). `saveForDispatchAndRecord()` composes MG-447's ticket with the history entry before hand-off. Qt
`PromptHistoryPanel` (undocked): search, list, Reuse into a BriefPanel, Delete with confirmation; BriefPanel records
on Plan song when given a history recorder.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets; SQLite via Qt Sql (mg_workspace_qt).

**Primary Dependencies**: MG-319 schema and migration pinning (`src/workspace/schema.cpp`, `cmake/MidiGenesisWorkspaceSchema.cmake`),
MG-322 service (`snapshot`, `info`), MG-323 SQLite adapter, MG-491 secure_delete, MG-447 brief and ticket.

**Storage**: new table only; existing rows untouched; `requiredTables` gains `prompt_history`; schema checks updated to
version 8 (Qt-free schema check, SQLite tests, Python schema tests).

**Testing**: `core.composer_history` (Qt-free, MemoryWorkspaceStore): record three briefs (with branch head), reopen and
list (newest first, equal); search table against an oracle (case, fields, erased excluded, empty query, refusals);
reuse equals stored brief; erase: text and structure empty, marker set, song fingerprint (every revision record,
branch head, checkpoints, sessions, events count excluding nothing new... only history row changed) identical; erase
twice/unknown refused; read-only refused; history bound refused; transcripts untouched (transcript list identical);
saveForDispatchAndRecord: entry exists when the dispatcher runs, failing record = no dispatch. `test_prompt_history_sqlite`
(Qt test in tests/workspace_qt or tests/qt): real file: record, reopen, search, erase - the erased text bytes are absent
from the database file (byte scan of the file after a checkpoint fold), schema version 8, in-place upgrade from a
schema-7 file keeps rows. `test_prompt_history_panel` (Qt offscreen): names, search narrows, Reuse fills the brief
(no transport), Delete with confirmation updates the list and leaves the head token unchanged.

**Constraints**: core Qt-free; no network; deletion never touches versions/sessions/audit/transcripts.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass. |
| II Qt-free core | Pass: history logic in mg_core; SQL in mg_workspace_qt. |
| IV Correctness/limits | Pass: bounded sizes, typed errors. |
| V Test-first | Pass. |
| VII Privacy | Pass: user-controlled deletion; honest copies notice; no secrets; S804/S805 registered. |
| Studio 2.0 | Pass: prompts saved before requests; transcripts separate; deletion does not remove musical work. |

Post-design re-check: pass. Schema change is additive with a pinned migration (same procedure as MG-546).

## Project Structure

```text
src/workspace/schema/0008_prompt_history.sql; src/workspace/schema.cpp; include/midigenesis/workspace/schema.h;
cmake/MidiGenesisWorkspaceSchema.cmake; include/midigenesis/workspace/store.h; src/workspace/store.cpp;
src/workspace_qt/sqlite_store.cpp; include/midigenesis/workspace/health.h / src/workspace/health.cpp (forwarding)
include/midigenesis/composer/prompt_history.h, src/composer/prompt_history.cpp
src/gui/prompt_history_panel.{h,cpp}; src/gui/brief_panel.{h,cpp} (optional recorder)
tests/core_standalone/composer_history_check.cpp, tests/composer.cmake, tests/workspace_qt/test_prompt_history_sqlite.cpp,
tests/gui/test_prompt_history_panel.cpp; schema expectation updates in existing schema tests
docs/round3/research/mg-450-prompt-history.md, sources S804, S805
```

## Thread and transaction boundaries

UI thread; each record/erase is one store write transaction; reads are read transactions. Recording happens after the
brief checkpoint (MG-447) and before the dispatcher callback; no transaction is open during dispatch.

## Complexity Tracking

Schema migration 0008 is required for real deletion (checkpoint drafts and events are immutable). Other agents may also
add a migration numbered 0008; the lead renumbers on merge if so (documented in the report).
