# Implementation Plan: MG-387 History search

**Branch**: `worktree-agent-aff07b9121ee7c764` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free read model `mg::ws::HistoryIndex` (new `history_search.h/.cpp` in mg_core) builds one `HistoryEntry` per
retained version from one MG-377 graph snapshot: MG-378 attribution (`revisionMetadata`), the decisions whose result is
the version (and reject decisions whose base is the version), and the change compared with the first parent through
the MG-383 identity diff (`diffEnvelopes`), reduced to touched tracks (id, lower-case name, GM program) and touched
sections (lower-case label, start bar). Each entry is filed into lookup lists (sequence-sorted vectors) per filter value:
author kind, role, provider profile, model, decision kind, track id, track name, program, section label and section
start bar, plus one (time, sequence) array for windows. `query()` validates the query, picks the shortest applicable
lookup list, intersects with the others by sequence and returns newest first with a cursor. `extend()` indexes only
versions with a sequence above the last indexed one (versions are immutable). A pure `scanHistory()` oracle applies the
same predicates entry by entry for tests. The studio gets Edit > Search history... (Ctrl+Alt+H): a dialog with the filter
fields, a result list (time, author, provider, operation, summary) and keyboard access; it never writes. No migration.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the dialog only
**Primary Dependencies**: mg_core workspace (service, revision graph, metadata, version diff)
**Storage**: reads `revisions`, `revision_parents`, `branches`, `events`, `decisions`, blobs; no writes, no migration
**Testing**: `core.workspace_history_search_standalone` (MemoryWorkspaceStore; planted cases per filter; 200 seeded
histories x random queries against `scanHistory`; incremental vs rebuild; examined-entry bound; nothing written);
Qt `test_workspace_versions` slot `historySearchSurvivesReopen` (SQLite reopen gives identical results); studio test
`test_studio_history_search` (dialog filters, accessible names, keyboard, nothing written)
**Performance Goals**: 500 versions indexed + queried in interactive time on the reference host (reported)
**Constraints**: ADR 0008 (search writes nothing, so no edit path is added); keyboard.md, capability map, UX inventory
**Scale/Scope**: O(V x diff) build, O(shortest list x filters x log) query

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first core | Pass: Qt-free, network-free index in mg_core |
| V Test-first | Pass: red build first, independent scan oracle |
| VI Honest | Pass: missing provenance never matches a provider filter; timing reported for the host only |
| VII Privacy | Pass: indexes ids, labels, roles, profile ids and model labels only; no prompts or transcripts |
| Studio 2.0 | Pass: read only; keyboard-accessible dialog |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/history_search.h
src/workspace/history_search.cpp           (added to mg_core sources)
tests/core_standalone/workspace_history_search_check.cpp
tests/workspace_alternatives.cmake         (core test registration)
tests/workspace_qt/test_workspace_versions.cpp (historySearchSurvivesReopen)
src/gui/history_search_dialog.{h,cpp}, src/gui/mainwindow.cpp, src/gui/document.{h,cpp}
tests/gui/test_studio_history_search.cpp
docs/round3/research/mg-387-history-search.md, docs/research/sources.json, source-register.md (S800)
docs/round3/ux/* (inventory, capability map), docs/guides/keyboard.md (if present)
```

## Thread and transaction boundaries

`build()` takes the graph from one read snapshot and reads metadata and content of the listed (immutable) versions;
later versions are not in that graph and are added by `extend()`. Nothing is written; the dialog runs on the GUI thread
over the studio's service.

## Fixture and oracle

Planted: main with person edits to "Piano" (program 0) in intro bars 0-7; agent `bass` via profile `local-qwen` model
`qwen3` editing "Bass" (program 33) in chorus bars 8-15; agent `harmony` via `claude` editing chords in the chorus;
approval, merge, restore and a rejected proposal; clock injected with fixed times (window edges exact). Seeded: 200
histories (random edits on 3 tracks and 3 sections, random authors/providers, branches and merges) x 20 random queries;
oracle = `scanHistory` (linear predicate over all entries, sorted by sequence descending), compared field-for-field.

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| In-memory index, incremental | Versions are immutable; no migration needed | SQL index tables (migration, second authority) |
| First-parent diff for touch facts | Matches what the version changed when prepared | Diff vs all parents (merge noise) |
