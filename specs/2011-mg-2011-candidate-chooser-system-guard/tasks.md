---
description: "Task list for MG-2011 A rejected candidate cannot be promoted"
---

# Tasks: MG-2011 A rejected candidate cannot be promoted (CAP-0436, AC-1)

**Tests**: required by the ledger acceptance.

**Feature CTest regex**: `^backlog\.cap_0436\.ac01_refuse_promotion_disabled_rejected_o$|^core\.(candidate_rejection_standalone|candidate_branch_promotion_standalone|workspace_candidate_promotion_standalone)$`

**Planted faults** (driver only; production code has no bypass):
- F1 (ledger fault "a rejected candidate is promoted"): the driver's `expectRefusedUnchanged` check is run on a promotion of a second, never-rejected candidate, which succeeds; the check must report "rejected candidate promoted" (proves the check sees a promotion and a changed main token).
- F2: the stage-then-reject race: stage a promotion, reject the candidate, then `commitPromotion`; must refuse with `ws.promote.rejected` and main unchanged.
- F3: reject, reinstate, promote: must succeed (the guard reads the current disposition, not any old rejection).

## Phase 1: Setup

- [X] T001 (built, g7-build7.log; prints OK, g7-final-2.log) Create tests/core_standalone/rejected_promotion_check.cpp printing `rejected_promotion_check: OK`, modelled on the candidate_rejection_core_check driver (memory workspace, main with one note, one assistant candidate version on a draft branch authored `agent:<role>`)
- [X] T002 (registered; ctest ran it and it passed, g7-final-2.log) Register `backlog.cap_0436.ac01_refuse_promotion_disabled_rejected_o` in tests/candidate_decisions.cmake after `core.candidate_rejection_standalone` (mg_test_program mg_core_tests rejected_promotion_check, link mg_core, mg_apply_flags, PASS_REGULAR_EXPRESSION "rejected_promotion_check: OK", TIMEOUT 300)

## Phase 2: Foundational

- [X] T003 (built, g7-build7.log; code and message checked in the feature test, g7-final-2.log) Declare `Status refuseRejectedCandidate(StoreReader& reader, const RevisionId& candidate);` in include/midigenesis/workspace/storage_budget.h beside `currentlyRejectedCandidates` and define it in src/workspace/storage_budget.cpp over the same newest-record-wins fold; error `ws.promote.rejected`, message "version <id> was rejected; reinstate it before promoting it"

## Phase 3: User Story 1 - promotion of a rejected candidate refused (P1)

**Goal**: no path promotes a rejected candidate. **Independent test**: the feature test.

- [X] T004 [US1] (comment at service.cpp:1502; keep-as-alternative step passes in the feature test, g7-final-2.log) Leave `WorkspaceService::promoteCandidate` (keep as alternative) unchanged (MG-509 contract); add a one-line comment in src/workspace/service.cpp naming MG-2011 and why it is not guarded
- [X] T005 [US1] (service.cpp:681; the feature test passed, g7-final-2.log) In src/workspace/service.cpp `WorkspaceService::prepare`, in the `req.mergeParents` loop, when `req.decision && req.decision->kind == DecisionKind::Promote`, call `refuseRejectedCandidate(rd, p)` after the existence check
- [X] T006 [US1] (done in stagePromotion at candidate_promotion.cpp:65, not in verifyCandidate, which rejecting itself also calls; the feature test passed, g7-final-2.log) In src/workspace/candidate_promotion.cpp `verifyCandidate`, after the hash check, take `auto rd = service.store().read();` (WorkspaceStore::read returns `Result<std::unique_ptr<StoreReader>>`) and call `refuseRejectedCandidate(*rd.value(), snap->revision.id)`; `stagePromotion` inherits it
- [X] T007 [US1] (backlog.cap_0436.ac01_refuse_promotion_disabled_rejected_o passed, g7-final-2.log) Driver: reject the candidate with `orch::rejectCandidate`; then (a) `ws::stagePromotion` into main refused with `ws.promote.rejected`, (b) `orch::keepAsAlternative` still succeeds and main is unchanged (MG-509); record before/after main token, branch records and event count and assert equal; then F1-F3

## Phase 4: Polish

- [X] T008 (feature test passed, g7-final-2.log; core.candidate_rejection_standalone, core.candidate_branch_promotion_standalone and core.workspace_candidate_promotion_standalone passed, g7-regress.log; both guard plants turned it red, g7-plants.tsv) Run the feature regex through the test token; the three existing promotion and rejection tests pass unchanged
- [x] T009 (closed without a change: Keep stays allowed for a rejected candidate (spec, Clarifications of 2026-12-22, MG-509); promotion is refused at every door, with the way back in the message (test_mg4888_rejected_everywhere, no. 1989 Passed in gate 38, run 20261231T112840Z at 61ca852466). Independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-low-3-fixed-1231.md, section "MG-2011 against its acceptance", sha256 70e3f89516, read at ee3f57000f) Split MG-2011 part 2 (studio window slot): disable Promote/Keep for rejected candidates in the candidate browser (src/gui) with the same message; proposed in plan.md for the lead

## Dependencies

T001-T003, then T004-T006 (T004 and T005 share service.cpp, sequential; T006 [P] with them), then T007.

## Implementation Strategy

Single story, about 1.5 hours, offline.

## Gate 4c review (2026-12-25)

- T009 open: the studio-window split (part 2) is proposed in plan.md only; no ledger id holds it and src/gui does not disable Promote/Keep. The lead must allocate the split id (then T009 can be ticked as done-by-split) or keep it open. (Closed 2026-12-31 without a change, see T009.)
