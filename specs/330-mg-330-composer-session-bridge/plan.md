# Implementation Plan: MG-330 Composer session bridge

**Branch**: `worktree-agent-adf6eb756eeebc91e` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Split `src/gui/composer_session.*` into `ComposerSessionService` (QObject; owns the MG-202 state, the MG-218
coordinator, the background run, provider choice, consent, status, the MG-327 base token and the MG-330 durable record)
and `ComposerSessionPanel` (a view: brief/budget inputs, buttons and tables, connected to the service's `updated()`).
The panel keeps its public API (tests and the studio window unchanged) by forwarding; a new constructor takes a service
owned elsewhere. `MainWindow` (one separate block) owns the service and gives it to the panel; after attaching a
workspace it calls `restoreFromWorkspace()`.

Durability (workspace mode): Qt-free `include/midigenesis/workspace/session_record.h` (`SessionRecord`,
`mg.composer.session/1` JSON with bounds, `markInterrupted`). After each run and decision the service saves every
staged proposal's candidate - the staged result score read through a new read-only `orch::CompositionState::
pendingResult(id)` - with MG-329 `saveCandidate` (agent `composer`, draft branch `session/<id>-<seq>`) and writes the
record into the checkpoint draft bundle (MG-328, key `composer.session`). `restoreFromWorkspace()` reads it (no
provider, no network), marks unfinished work interrupted and lists the proposals; approving a restored proposal calls
`StudioDocument::acceptStoredCandidate` (base token, locks, hash). Legacy mode: no persistence, behaviour unchanged.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets/Concurrent
**Primary Dependencies**: MG-202 state, MG-218 coordinator, MG-327 document, MG-328 drafts, MG-329 candidate storage
**Testing**: `core.workspace_session_record_standalone` (record round trip, bounds, schema refusal, interruption);
Qt `test_session_workspace` (panel recreation, reopen restore without provider, exact approval, stale refusal); existing
`test_composer_session`, `test_document_workspace`, `test_studio`, `test_provider_entrypoints` unchanged
**Constraints**: no provider call or consent prompt on restore; coordinator internals not serialized (documented)

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: record and pendingResult in mg_core |
| III Optional integrations | Pass: provider/consent behaviour unchanged; restore offline |
| V Test-first | Pass |
| VI Honest | Pass: interrupted tasks labelled; no resumed-run claims |
| VII Privacy | Pass: record holds role ids, statuses, tokens, hashes; provider mode label only |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/session_record.h, src/workspace/session_record.cpp           (new)
include/midigenesis/orchestration/state.h, src/orchestration/state.cpp                   (pendingResult, read only)
src/gui/composer_session.h/.cpp                                                          (service + panel view)
src/gui/document.h/.cpp                                                                  (acceptStoredCandidate, MG-329)
src/gui/mainwindow.h/.cpp                                                                (service ownership; restore in the MG-327 block)
tests/core_standalone/workspace_session_record_check.cpp, tests/gui/test_session_workspace.cpp
docs/round3/research/mg-330-composer-session-bridge.md
```

## Complexity Tracking

| Choice | Why | Rejected alternative |
|---|---|---|
| Record + candidates instead of serializing the coordinator | Coordinator/role DAG persistence is the orchestration phase (MG-357+); outcomes are what must survive | Serializing private coordinator state now (large, duplicates future work) |
