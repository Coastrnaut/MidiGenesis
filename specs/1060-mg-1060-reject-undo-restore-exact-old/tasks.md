# Tasks: Reject and undo restore the exact old revision (MG-1060)

**Input**: Design documents from `specs/1060-mg-1060-reject-undo-restore-exact-old/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md; MG-1059 T018/T019 done
**Tests**: requested (spec Independent Tests); expected values written before code.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Confirm MG-1059 is implemented and green on the branch (`core.regen_scope_standalone`), no further merges needed

## Phase 2: Foundational

- [X] T002 Declare `ProposalId`, `ProposalState` (Pending, Rejected, Accepted, Stale) and `ProposalSet` (add(proposal, seed), state, get, seed, reject, rejectAll, markAccepted; each entry keeps its seed, FR-001) with errors `regen.proposal_state`, `regen.proposal_unknown`, `regen.proposal_rejected` in include/midigenesis/generators/edit.h
- [X] T003 Add `core.regen_undo_standalone` and `core.regen_import_oracle` registrations to tests/regen_scope.cmake
- [X] T004 Create tests/core_standalone/regen_undo_check.cpp skeleton with a MemoryWorkspaceStore + WorkspaceService fixture and an identity snapshot (head id, token, content hash, canonical event hash, version count), printing `regen_undo_check: OK`

## Phase 3: User Story 1 - audition and reject write nothing (P1)

**Goal**: rejecting all proposals or stopping before commit leaves the song exactly as it was. **Independent test**: snapshot equal 4 of 4 values plus version count.

- [X] T005 [US1] Write US1 cases first in tests/core_standalone/regen_undo_check.cpp: two proposals (seeds 1, 2) read then rejectAll -> snapshot equal; cancel writes nothing; stop before commit (drop the service, reopen on the same memory store) -> snapshot equal; accepting a rejected id -> `regen.proposal_rejected`; undo is not available after reject-all and after the stop case (FR-002)
- [X] T006 [US1] Implement `ProposalSet` in src/generators/edit.cpp (pure value class, 1-based ids, no IO)
- [X] T007 [US1] Build and run `core.regen_undo_standalone` through the tokens; fix until green

## Phase 4: User Story 2 - accept, undo, redo, stale (P1)

**Goal**: undo restores the exact prior canonical events; stale and out-of-scope refused. **Independent test**: hashes A, B, A, B; lineage A, B, undo-of-B.

- [X] T008 [US2] Write US2 cases in tests/core_standalone/regen_undo_check.cpp: accept -> B; `DocumentBridge::undo()` -> content and event hash equal A, metadata target A, history order A, B, undo-of-B; redo -> hash B; a second pending proposal becomes stale and is refused `ws.service.stale` with no retry; planted out-of-scope result refused `ws.service.out_of_scope`, nothing stored
- [X] T009 [US2] Implement `ws::acceptFromSet(service, set, id, branch, actor)` in include/midigenesis/workspace/scoped_accept.h and src/workspace/scoped_accept.cpp (acceptScopedProposal then markAccepted; refuse stale/rejected before any service call)
- [X] T010 [US2] Run the targeted tests through the test token; fix until green

## Phase 5: User Story 3 - imported locked hook with new bass and drums (P2)

**Goal**: an imported hook stays exact while bass and drums are generated around it; the result is study-ineligible. **Independent test**: oracle comparison of hook.mid and out.mid, eligibility after import, accept and undo.

- [X] T011 [P] [US3] Write tests/core_standalone/regen_scope/RegenImportOracle.cmake: `mg_oracle_smf --tuples` on hook.mid and out.mid, Lead tuples equal, new-track tuples inside [0, bar 5), `--spans` strict pairing, new Drums tuples on channel index 9, exported tempo and meter equal to the import (FR-007) (FR-010: oracle output and the test's hand-written hook notes only)
- [X] T012 [US3] Write the US3 case in tests/core_standalone/regen_undo_check.cpp: write the owned synthetic 4-bar hook, import (`source` = `smf-import`), lock the hook track, add empty Bass and Drums, regenerate bars 1-4 with role defaults, accept, write out.mid; `studyEligibility` false with reason `imported_without_rights` after import, accept and undo
- [X] T013 [P] [US3] Create include/midigenesis/core/provenance_rights.h and src/core/provenance_rights.cpp: `studyEligibility(const Composition&)` -> `{eligible, reason}`; ineligible when `source` == `smf-import` and `source.rights` != `owned-shareable`; add to the core sources
- [X] T014 [US3] Run the targeted tests through the test token; fix until green

## Phase 6: Polish

- [X] T015 Save evidence/regen-undo-ctest.log (targeted run output) in this feature folder
- [X] T016 Run `^(governance|docs)\.`, governance.r8_module_edges and the touched-area tests (core, workspace) through the test token (known integ failures excepted)

## Dependencies

MG-1059 -> T001 -> T002-T004 -> US1 -> US2 -> US3 -> Polish. US3 needs US2's acceptance path; T013 is independent of US1/US2.

## Parallel examples

- T011 (oracle driver) and T013 (studyEligibility) beside T012.

## Implementation strategy

MVP = US1 (reject writes nothing); then US2 (undo exactness), then US3; each ends with a green targeted run and a commit.

## Follow-up from the converge audit (2026-12-12)

- [X] T020 Give the imported-hook flow its own reject and undo hash control in `us3` of `tests/core_standalone/regen_undo_check.cpp` (`core.regen_undo_standalone`): a rejected proposal leaves the whole identity unchanged, undo of the accepted one restores the score, envelope and event hashes and the hook notes (acceptance RR22-0003) - written, not run: run deferred to the final test run
