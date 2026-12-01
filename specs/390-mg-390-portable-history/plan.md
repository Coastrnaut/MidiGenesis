# Implementation Plan: MG-390 Portable history

**Branch**: `worktree-agent-aff07b9121ee7c764` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

New Qt-free `include/midigenesis/workspace/history_manifest.h` / `src/workspace/history_manifest.cpp`:
`buildHistoryManifest(StoreReader&)` -> `HistoryManifest` (schema `mg.history/1`): branches (id, name, kind, head, fork,
archived; by id), versions (id, sequence, branch, parents in order, envelope/score/plan/constraints/locks hashes, author;
by sequence), active names (name, revision; by name), removed sequences (MG-389 cleanup records), objects (sorted unique
hashes: every version's parts plus MG-363 candidate records and patches named by `candidate.stored` events and MG-388
`candidate.promoted` records that are still stored) and `digest` = SHA-256 of the canonical JSON without the digest.
`historyManifestToJson` / `historyManifestFromJson` (`ws.backup.manifest` on malformed input) and
`verifyHistoryObjects(StoreReader&, manifest)` (every listed object present and verified).

`SnapshotSummary` (backup.h) gets `std::optional<HistoryManifest> history`; `summarizeSnapshot` fills it, the summary
JSON writes `"history"` when present and reads it when present. `verifyBackupFolder` compares the recomputed summary
with the manifest's, ignoring the history only when the manifest has none (backups written before MG-390 stay valid);
the listed objects' bytes are re-hashed by the store's integrity report and every version is decoded on restore
(MG-349), and `verifyHistoryObjects` checks them explicitly after an import. Because the MG-353 archive embeds and verifies the MG-347 backup manifest, every
archive now carries and verifies the history; MG-354 import restores the database and the test compares histories.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Storage**: no migration; manifest format `mg.backup/1` gains an optional member
**Testing**: core `core.workspace_history_manifest_standalone` (memory store: determinism, JSON roundtrip, digest changes
on every kind of change, removed sequences, objects verified, no transcript or key text in the JSON); Qt
`test_history_portability` (SQLite: planted history with alternatives, promotion, merge, names, cleanup and a transcript
holding a key-shaped fake string; exportArchive -> importArchiveAsNewWorkspace; equal history manifests, every version
decodes, graph clean, transcript absent; altered manifest refused; a manifest without history still verifies)
**Constraints**: existing backup/archive tests stay green

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first core | Pass |
| V Test-first | Pass |
| VI Honest | Pass: large-history size bound stated as an estimate |
| VII Privacy | Pass: ids, hashes, person-typed names and author labels only; transcripts excluded by default |
| Studio 2.0 | Pass: portable archive keeps every revision and alternative |

## Project Structure

```text
include/midigenesis/workspace/history_manifest.h, src/workspace/history_manifest.cpp
include/midigenesis/workspace/backup.h, src/workspace/backup.cpp
tests/core_standalone/workspace_history_manifest_check.cpp, tests/workspace_alternatives.cmake
tests/workspace_qt/test_history_portability.cpp, tests/CMakeLists.txt
docs/round3/research/mg-390-portable-history.md, source S804
```

## Fixture and oracle

Oracle: the source workspace's own history manifest (computed before export) and its per-version content hashes; the
imported workspace must reproduce both exactly.
