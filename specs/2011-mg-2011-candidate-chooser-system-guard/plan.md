# Implementation Plan: MG-2011 A rejected candidate cannot be promoted (CAP-0436)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One workspace-level check, `Status refuseRejectedCandidate(StoreReader& reader, const RevisionId& candidate)`, declared in `include/midigenesis/workspace/storage_budget.h` beside `currentlyRejectedCandidates(StoreReader&)` and defined in `src/workspace/storage_budget.cpp` over that fold (newest `candidate.rejected` / `candidate.reinstated` record per subject wins). It returns `ws.promote.rejected`, message "version <id> was rejected; reinstate it before promoting it". It is called on both promotion steps into a branch:

1. **Keep as alternative is NOT guarded** - `WorkspaceService::promoteCandidate` / `orch::keepAsAlternative` stay as MG-509 defines them (tests/core_standalone/candidate_rejection_check.cpp:150-152 keeps a rejected candidate on purpose); it never changes main. Guarding it needs an owner ruling (recorded in the spec Clarifications).
2. **Stage** - `verifyCandidate` (src/workspace/candidate_promotion.cpp) after its hash check, on a fresh `service` read; `stagePromotion` therefore refuses before any merge (Clarifications).
3. **Accept** (in the commit transaction, so a rejection saved earlier always wins, FR-002) - `WorkspaceService::prepare` (src/workspace/service.cpp, the `req.mergeParents` loop) when `req.decision && req.decision->kind == DecisionKind::Promote`: each merge parent is checked with the same reader as the commit. `DocumentBridge::promote` (src/workspace/document_bridge.cpp) is the only caller that sets this decision kind for merges (via `commitPromotion`). Ordinary merges (other decision kinds) are untouched.

Order: existing refusals (read-only, actor, text, name, revision, author, hash) stay first, so FR-004 holds and existing tests keep their codes.

Test: `tests/core_standalone/rejected_promotion_check.cpp`, registered as `backlog.cap_0436.ac01_refuse_promotion_disabled_rejected_o` in `tests/candidate_decisions.cmake`. It builds a memory workspace with one assistant candidate on a draft branch, rejects it through `orch::rejectCandidate` (candidate_rejection.h), and runs stage, accept-after-reject, keep (still allowed) and the reinstate path.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core workspace, orchestration candidates · **Storage**: reads existing rejection events; writes nothing new · **Testing**: CTest driver · **Target Platform**: Windows record, Linux/macOS dev · **Project Type**: core library · **Performance Goals**: one event scan per promotion (promotion is rare and person-driven) · **Constraints**: refusals store nothing; old projects replay unchanged · **Scale/Scope**: as today

## Constitution Check

I PASS · II deterministic PASS · III no provider PASS · IV stored records unchanged; projects without rejection records behave as today PASS · V one test with a planted fault PASS · VI no metrics PASS · VII nothing leaves the machine PASS. Post-design: PASS.

## Project Structure

```text
specs/2011-mg-2011-candidate-chooser-system-guard/ plan.md research.md data-model.md quickstart.md contracts/rejected-promotion.md tasks.md
include/midigenesis/workspace/storage_budget.h
src/workspace/storage_budget.cpp
src/workspace/service.cpp
src/workspace/candidate_promotion.cpp
tests/core_standalone/rejected_promotion_check.cpp
tests/candidate_decisions.cmake
```

## Complexity Tracking

None. The proposed part 2 (disable Promote and Keep in the studio window) was closed without a change on 2026-12-31 (T009): Keep stays allowed for a rejected candidate (spec, Clarifications, MG-509); promotion is refused at every door, with the way back in the message (test_mg4888_rejected_everywhere).
