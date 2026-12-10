# Implementation Plan: Reject and undo restore the exact old revision

**Branch**: `round8/mg-1059-1071-regen` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1060-mg-1060-reject-undo-restore-exact-old/spec.md`

## Summary

Add an in-memory `edit::ProposalSet` (pending / rejected / accepted per proposal of one base) next to MG-1059's
`ScopedProposal`, a workspace function that accepts one member through MG-1059's `ws::acceptScopedProposal` and marks
the others stale, and a core study-eligibility check over the song's provenance metadata. Prove with a Qt-free
`regen_undo_check` (memory store + `ws::DocumentBridge` for preview, undo and redo): reject-all writes nothing, a
dropped service before commit leaves the head, accept-then-undo restores the base's content hash and MG-1059
canonical event hash with the recorded lineage, and an imported locked hook gets bass/drums in scope with the hook
exact (independent oracle reads the imported and exported files).

## Technical Context

**Language/Version**: C++20, Qt-free mg_core; CMake script driver
**Primary Dependencies**: MG-1059 contract (ScopedProposal, proposeRegeneration, canonicalEventHash,
acceptScopedProposal); ws::WorkspaceService, MemoryWorkspaceStore, DocumentBridge (undo/redo), revisionMetadata;
midi readSmf/smfToComposition/compositionToSmf/writeSmf; `mg_oracle_smf --tuples/--spans`
**Storage**: in-memory proposal set; tests write files under the build tree
**Testing**: `core.regen_undo_standalone`, `core.regen_import_oracle` (new)
**Target Platform**: Windows x64 of record
**Project Type**: core library addition plus tests
**Constraints**: no change to the candidate store (MG-1072), to service undo semantics or to the studio; no new module
edge (generators and workspace edges as in MG-1059); implement after MG-1059
**Scale/Scope**: about 120 lines product, about 400 lines of tests

## Constitution Check

| Principle | Status |
|-----------|--------|
| II Offline deterministic core | Pass: memory store, no network or file IO in product code. |
| IV Verified MIDI correctness | Pass: imported hook compared with the oracle's reading of the imported file. |
| V Test-first | Pass: hashes recorded before the actions; planted stale/out-of-scope proposals. |
| VII Provenance and privacy | Pass: `source` and `source.rights` metadata; imported songs study-ineligible by default. |

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/generators/edit.h      # ProposalSet, ProposalState, ProposalId (continuation of MG-1059)
src/generators/edit.cpp                    # ProposalSet methods
include/midigenesis/workspace/scoped_accept.h  # acceptFromSet (marks others stale)
src/workspace/scoped_accept.cpp
include/midigenesis/core/provenance_rights.h   # studyEligibility(const Composition&) (new, core)
src/core/provenance_rights.cpp
tests/core_standalone/regen_undo_check.cpp     # (new) AC04 + AC06 product side; writes hook.mid, out.mid
tests/core_standalone/regen_scope/RegenImportOracle.cmake  # (new) oracle compare of hook notes and new tracks
tests/regen_scope.cmake                        # registration (file created by MG-1059)
```

## Design

1. **ProposalSet**: `add(ScopedProposal) -> ProposalId` (1-based counter), `state(id)`, `reject(id)`,
   `rejectAll() -> count`, `get(id)`; `markAccepted(id)` sets accepted and every other pending member `stale`
   (state name `stale`; acceptance of a stale or rejected member refused before any service call with
   `ws.service.stale` / `regen.proposal_rejected`). Pure value class, no IO.
2. **Audition**: preview is `DocumentBridge` free: the test "previews" by reading `get(id).result` (and, for the
   cancel case, `EditAutosave::beginPreview/cancelPreview` is not needed since the core preview never writes; the
   assertion is that the store's version count and head are unchanged).
3. **Accept**: `ws::acceptFromSet(service, set, id, branch, actor)` → `acceptScopedProposal` then `markAccepted`.
4. **Undo/redo**: `DocumentBridge::attach(service).undo()` / `.redo()`; checks read `revisionMetadata(head).target`
   and `history(branch, 3)` for the lineage A, B, undo-of-B.
5. **Stop before commit**: create proposals, destroy the `WorkspaceService` object, construct a new one on the same
   `MemoryWorkspaceStore`, compare head id, token, content hash, canonical event hash, history length.
6. **Imported idea (AC06)**: the test writes an owned synthetic 4-bar hook SMF (one Lead track) with the product writer,
   imports it with `smfToComposition` (`source` = `smf-import`), locks the hook track, adds empty Bass and Drums tracks,
   regenerates both in bars 1-4 (role defaults via `resolveStoredStrategy`), writes `out.mid`; the driver reads
   `hook.mid` and `out.mid` with the oracle and requires the Lead tuples equal, new tuples inside [0, bar 5) and
   `--spans` pairing. Study eligibility checked after import, accept and undo.
7. **Study eligibility**: `studyEligibility(c)` → `{eligible, reason}`; `source` == `smf-import` and
   `source.rights` != `owned-shareable` → ineligible `imported_without_rights`; everything else eligible.

## Tests (scenario → check)

| Scenario | Check |
|---|---|
| US1-1, SC-001 | record head id/token/content hash/event hash; add 2 proposals (seeds 1, 2); read each result; rejectAll; compare 4 values + version count |
| US1-2, SC-002 | cancel: no call writes; stop: drop service, reopen on same memory store, compare |
| US1-3 | accept rejected id → `regen.proposal_rejected` |
| US2-1/2, SC-003 | accept → B; undo → content hash and event hash equal A, metadata target A, history order; redo → hash B |
| US2-3/4, SC-004 | proposal at A after head moved → stale; planted out-of-scope result → `ws.service.out_of_scope`, nothing stored |
| US3, SC-005/006 | regen_import_oracle driver + eligibility after import/accept/undo |
