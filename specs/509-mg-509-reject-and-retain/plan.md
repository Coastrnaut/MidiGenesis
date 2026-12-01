# Implementation Plan: MG-509 Reject and retain

**Branch**: `worktree-agent-ac3a196cae6b5c601` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

New Qt-free module `orch/candidate_rejection.h` (mg_core):

- `rejectCandidate(service, ids, selection, rationale, actor, at)` checks caller (person only, not read-only, rationale
  <= 2000 bytes), resolves the MG-507 selection, opens ONE write transaction, re-reads the disposition fold inside it
  (refuses `cand.reject.already`), appends `candidate.rejected` (schema mg.rejection/1: candidate, candidate_hash,
  record, actor, rationale; subject = candidate version id) and commits. Nothing else is written.
- `reinstateCandidate(service, ids, revision, rationale, actor, at)` requires the material to load
  (`ws.service.revision` otherwise) and a current rejection (`cand.reject.not_rejected`), appends `candidate.reinstated`.
- `candidateDisposition`, `rejectedCandidates` (fold, reads only), `rejectionOptions` (can restore, material retained,
  MG-389 eligibility and reasons, exact `previewCleanup` plan when eligible).
- MG-389 integration: `ws::kCandidateRejectedEvent`/`kCandidateReinstatedEvent` and `ws::currentlyRejectedCandidates(reader)`
  in storage_budget.h; `cleanupCandidates(reader)` marks folded rejections `rejected` (eligibility unchanged).

Studio: the decisions panel gains Reject (Alt+J) and Restore (Alt+R), a reason field shared with the rejection, the row
status "rejected", and the options text (restore, cleanup eligibility and plan summary). Cleanup itself is not added to
the panel (the existing MG-389 History > cleanup flow performs it); the options text names it.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets
**Primary Dependencies**: MG-507 selection, MG-389 storage budget/cleanup, store events
**Storage**: events only (append-only); no migration
**Testing**: `core.candidate_rejection_standalone` (memory store; byte-identical oracle; reopen; cleanup plan exactness),
MG-389 regression `core.workspace_storage_budget_standalone`, panel test extension
**Constraints**: core Qt/network-free; only the explicit MG-389 path removes material

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first core | Pass |
| V Test-first | Pass: red build first |
| VI Honest | Pass: material retained and verified; options report real eligibility |
| VII Privacy | Pass: ids, hashes, person label, reason |
| Studio 2.0 | Pass: "preserve rejected candidates by default, explicit deletion"; person only; transactional |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/candidate_rejection.h, src/orchestration/candidate_rejection.cpp
include/midigenesis/workspace/storage_budget.h, src/workspace/storage_budget.cpp (fold rejections into the mark)
tests/core_standalone/candidate_rejection_check.cpp, tests/candidate_decisions.cmake
src/gui/candidate_decisions_panel.{h,cpp}, tests/gui/test_candidate_decisions_panel.cpp
docs/round3/research/mg-509-reject-and-retain.md (S903), docs/round3/ux/*
```

## Thread and transaction boundaries

Each reject/restore is one store write transaction on the store's thread with the fold re-read inside it. Reads use one
snapshot each.

## Fixture and oracle

Memory store; main v1; three MG-363 candidates (A, B, C) from v1, main advanced afterwards; A kept as an alternative
(MG-507) so cleanup is not offered for it. Oracle: revision count and ids, branch records, blob count/bytes, and events
other than rejection records identical before and after every reject/restore; fold after reopening; cleanup of rejected
B removes exactly the previewed plan, and B's rejection record survives.

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Event, not decision row | MG-389 pins versions named by decision rows | Decision row (would block explicit cleanup) |
