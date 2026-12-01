# Implementation Plan: MG-388 Candidate promotion

**Branch**: `worktree-agent-aff07b9121ee7c764` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Two promotion paths for an assistant's saved candidate version, both verified against the content hash the person
chose:

1. **Named alternative** - new `WorkspaceService::promoteCandidate(PromotionRequest, Actor)`: in ONE write transaction it
   refuses non-person callers, read-only workspaces, non-candidate versions (author not `agent:*`), a different content
   hash (`ws.promote.hash`), damaged content, a mismatching MG-363 candidate record (`ws.promote.record`) and taken
   branch or version names; then inserts an alternative branch whose head and fork point are the candidate version,
   appends `branch.created`, optionally `version.named`, records a `promote` decision (base = the candidate's first
   parent, result = the candidate) and a `candidate.promoted` event (candidate, content hash, record hash, branch,
   decision, version name). No version or content is written; main is untouched.
2. **Staged patch** - Qt-free `stagePromotion(service, target, candidate, hash, scope)` checks the candidate exactly as
   above (reading only) and returns `StagedPromotion{candidate, hash, StagedMerge}` from the MG-384 `stageMerge`
   (target <- candidate). Nothing is written. `commitPromotion(DocumentBridge&, staged, label)` is the person's
   compare-and-commit through new `DocumentBridge::promote(...)` (kind merge, candidate as second parent, decision
   `promote`, rationale naming the candidate hash; MG-382 origin guard); refused while conflicts remain, when the target
   moved (`ws.service.stale`) or locked material would change (`ws.service.locked`).

Studio: Edit > Promote candidate... lists candidate versions (assistant, provider, branch, summary) and offers "Keep as
named alternative" (branch and version name) or "Stage into the active branch" (summary, then accept). No migration.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the studio flow
**Primary Dependencies**: workspace service, MG-384 selective merge, document bridge, MG-378 metadata
**Storage**: existing `branches`, `decisions`, `events`; no migration
**Testing**: `core.workspace_candidate_promotion_standalone` (memory store: world snapshot of every branch head token,
history and undo state, names and blob stats before/after every promotion, staging and refusal; candidate hash before
and after; accepted patch parents; graph check); studio `test_studio_promotion` (real SQLite workspace, reopen)
**Constraints**: ADR 0008 (branch insert only in service.cpp); edit-path inventory rows for both paths
**Scale/Scope**: one candidate per call

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first core | Pass: Qt-free, no network |
| V Test-first | Pass: red build first |
| VI Honest | Pass: content re-verified; refusals write nothing |
| VII Privacy | Pass: ids, hashes and names only |
| Studio 2.0 | Pass: explicit person promotion; main untouched until accepted; no history rewriting |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/service.h        (PromotionRequest/PromotionResult, promoteCandidate)
src/workspace/service.cpp
include/midigenesis/workspace/candidate_promotion.h, src/workspace/candidate_promotion.cpp (stage/commit, candidate list)
include/midigenesis/workspace/document_bridge.h, src/workspace/document_bridge.cpp (promote)
tests/core_standalone/workspace_candidate_promotion_check.cpp, tests/workspace_alternatives.cmake
src/gui/document.{h,cpp}, src/gui/mainwindow.{h,cpp}, tests/gui/test_studio_promotion.cpp
docs/round3/architecture/edit-paths.md, docs/round3/research/mg-388-candidate-promotion.md, sources S871
docs/round3/ux/{keyboard.md,capability-map.md,inventory.*}
```

## Thread and transaction boundaries

Alternative promotion: every check and write in one service write transaction. Staging: one read of the candidate plus
the MG-384 read path. Acceptance: one service commit through the bridge.

## Fixture and oracle

main v1..v3 (person), candidate C1 by agent `bass` (provider local-qwen/qwen3) saved with `saveCandidate` from v2,
candidate C2 from v3 changing a locked note. Oracle: captured world before/after (heads, histories, undo targets, names,
blob count and bytes) and the candidate's hash; expected parents of the accepted version; expected decision kinds.

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| New service method | Branch, name, decision and record must be one save; branch writes are service-only | Separate createBranch + nameVersion calls (partial state on failure) |
| Bridge `promote` | Same compare-and-commit as merge with a `promote` decision | Reusing commitMerge (decision would read "merge") |
