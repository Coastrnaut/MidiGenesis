# Implementation Plan: MG-507 Candidate branch promotion

**Branch**: `worktree-agent-ac3a196cae6b5c601` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A selection-based layer over the MG-388 promotion for the comparison phase. New Qt-free module
`orch/candidate_branch.h` (mg_core):

- `resolveSelection(service, {candidate, expectedHash})` turns the comparison's selection - a candidate version id
  (`rev_...`) or an MG-363 candidate record hash (64 hex) - into a verified `SelectedCandidate` (version, content hash,
  draft branch, role, provider, and the MG-363 record when one names the version). Reads only.
- `suggestAlternativeName(service, selected)` returns "<role> alternative" or the first free "<role> alternative N"
  (ASCII case-insensitive against every branch name).
- `keepAsAlternative(service, selection, name, versionName, rationale, actor)` captures every branch record and main's
  token, calls `WorkspaceService::promoteCandidate` (the one-transaction save, record hash attached), re-reads, and
  returns a `BranchPromotionReceipt` (promotion result, candidate, main token before/after, unchanged branch names,
  earlier alternatives of the same candidate).
- `alternativeOrigin(service, branch)` and `alternativesOfCandidate(service, revision)` derive origins from the durable
  `candidate.promoted` records, attach the MG-363 record, and re-verify the candidate content (`verified`).

Studio: new `CandidateDecisionsPanel` (src/gui/candidate_decisions_panel.*; grows in MG-508..MG-510) listing candidate
versions with role, provider and status; "Keep as alternative" (Alt+K) with the suggested name in an editable field and
the origin shown after promotion. Opened from Edit > Candidate decisions... (one new action in mainwindow).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel
**Primary Dependencies**: MG-388 `promoteCandidate`, MG-363 candidate store, MG-378 revision metadata
**Storage**: existing branches, decisions, events, blobs; no migration
**Testing**: `core.candidate_branch_promotion_standalone` (memory store; world oracle), `test_candidate_decisions_panel`
(offscreen, keyboard), regression `core.workspace_candidate_promotion_standalone`
**Constraints**: core Qt/network-free; branch inserts stay in service.cpp (ADR 0008); no new mutation path besides the
existing promoteCandidate (edit-path inventory row added for the new entry symbol)
**Performance Goals**: origin lookup bounded by `kMaxCandidateEventsScanned`
**Scale/Scope**: one candidate per call

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake/Qt Widgets only |
| II Local-first core | Pass: Qt-free, no network, no filesystem |
| IV Locks | Pass: no music changes; locks untouched |
| V Test-first | Pass: red build log before implementation |
| VI Honest | Pass: origin re-verified; no origin invented for non-candidate branches |
| VII Privacy | Pass: ids, hashes, role and provider labels only |
| Studio 2.0 | Pass: person-only, one transaction, main untouched, durable origin |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/candidate_branch.h, src/orchestration/candidate_branch.cpp
tests/core_standalone/candidate_branch_promotion_check.cpp, tests/candidate_decisions.cmake (+1 include line)
src/gui/candidate_decisions_panel.{h,cpp}, src/gui/mainwindow.{h,cpp} (one action), tests/gui/test_candidate_decisions_panel.cpp
docs/round3/research/mg-507-candidate-branch-promotion.md, source S900; docs/round3/architecture/edit-paths.md (row)
docs/round3/ux/* regenerated inventory
```

## Thread and transaction boundaries

Resolution, suggestion and origin are reads (one or more read snapshots). The save is the single MG-388 service write
transaction. The receipt's before/after reads bracket it on the same thread (the store's single writer).

## Fixture and oracle

Memory store; main v1 (person, 4 bars, one locked note), two MG-363 candidates (bass role, provider label, mock flag)
stored for one task from v1; main then advanced by the person. Oracle: list of all branch records, main history (ids),
main undo state and blob count before/after; after promotion exactly one new branch whose head and fork point are the
candidate and whose content hash equals the record's candidate hash. Refusals compare the whole oracle plus event and
decision counts.

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Origin derived on read | Durable record already exists (candidate.promoted) | New origin table (migration for no benefit) |
| orch module (not ws) | Needs MG-363 records (orch) | Putting record parsing in workspace (layering inversion) |
