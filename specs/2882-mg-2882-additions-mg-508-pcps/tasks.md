# Tasks: Propose a track/bar subset of a candidate (MG-2882)

**Input**: Design documents from `specs/2882-mg-2882-additions-mg-508-pcps/`

**Tests**: requested (three backlog.mg_2882.ac01_* tests).

## Phase 1: Setup

- [X] T001 Keep RESUME.md in the spec folder while the id is in progress

## Phase 2: Foundational

- [X] T002 Declare `Result<ws::SavedCandidate> proposeSelection(ws::WorkspaceService& service, const SelectivePreview& preview, std::string agentRole, std::string reason, std::optional<ws::ProviderRef> provider = std::nullopt)` in include/midigenesis/orchestration/selective_acceptance.h with its refusal list (contracts/propose-selection.md) and include workbench_bridge.h

## Phase 3: User Story 1 - An assistant proposes part of a candidate (P1)

**Independent test**: `backlog.mg_2882.ac01_propose_selection` passes.

- [X] T003 [US1] Implement proposeSelection in src/orchestration/selective_acceptance.cpp: refuse `cand.partial.unsafe` when problems remain, `cand.partial.preview` when `ws::envelopeHash(staged.merge.proposed) != previewHash`, `ws.service.stale` when `service.snapshot(target)` token differs from `staged.merge.currentToken`; then `ws::saveCandidate(service, head, "partial", proposed, agentRole, reason, selectionText(selection), provider)` with reason `partial proposal of <candidate> (<hash>): <selection>; preview <previewHash>: <caller reason>` clipped to the workspace reason limit; return the saved candidate
- [X] T004 [US1] Write tests/core_standalone/propose_selection_check.cpp mode `propose`: MG-508's fixture (song, person edit v2, candidate changing Bass bars 1-2 and 5, Lead move, chord, Pad); preview Bass bars 1-2; propose through a function pointer; assert proposal hash == preview hash, target head unchanged, draft branch has exactly one version after its fork, candidate unchanged; approve with `ws::acceptStoredCandidate(person, rev, hash, headToken, label, origin)`; assert target +1 version, head hash == preview hash, notes equal the oracle (current + Bass bars 1-2 only); bar 5 still previewable and safe with chords; print the OK line

## Phase 4: User Story 2 - Unsafe, stale and locked proposals are refused (P1)

**Independent test**: `backlog.mg_2882.ac01_refusals` passes.

- [X] T005 [US2] Mode `refusals`: unsafe (Lead bar 3 moved outside), changed preview (a copy whose previewHash is altered), stale (person edits after the preview), locked (candidate prepared before a lock, preview unsafe conflict), agent approval (service commit of the proposal onto main as `Actor::agent` with kind approval refused), read-only store (`setReadOnly(true)`); each leaves the store's sequence, events and every branch head unchanged; print the OK line

## Phase 5: User Story 3 - The checks catch planted faults (P2)

**Independent test**: `backlog.mg_2882.ac01_planted` passes.

- [X] T006 [US3] Mode `planted`: run the `propose` assertions with a planted function that commits the preview on the target branch as the person, and the `refusals` unsafe assertion with a planted function that skips the safety check; each must fail; print `propose_selection_check: OK planted (2/2 caught)`
- [X] T007 Register the program (mg_test_program in mg_core_tests, linked to mg_core) and the three tests in tests/candidate_decisions.cmake with their OK lines (no `;` in the patterns) and TIMEOUT 300

## Phase 6: Polish

- [X] T008 Add the three test names to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted); honesty entry only if governance.r6_test_honesty asks
- [ ] T009 Build mg_core_tests and run `^(backlog\.mg_2882\.|core\.selective_acceptance_standalone$|governance\.(gate_core_step_dropped_list|r6_test_honesty|interface_index)$)`
- [ ] T010 Delete RESUME.md and commit

## Dependencies

T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010 (one check file; sequential).

## Implementation Strategy

MVP is US1; US2 and US3 prove refusals and the checks.

## Phase 7: Convergence

- [X] T011 Refuse a preview whose result equals the target head with `ws.service.noop` before saveCandidate writes a branch, in src/orchestration/selective_acceptance.cpp, and cover it in the forged-lock case of tests/core_standalone/propose_selection_check.cpp per FR-004a (missing)
