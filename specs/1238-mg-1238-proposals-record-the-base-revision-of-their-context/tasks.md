# Tasks: Proposals record the base revision of their context (MG-1238)

**Input**: spec.md, plan.md, data-model.md, contracts/proposal-context.md, research.md

## Phase 1: Setup

- [X] T001 Add the header include/midigenesis/workspace/stale_proposal.h with `ProposalContext` (baseRevision, baseToken, scopeTracks ascending, begin, end, readTracks) and `ContextFinding` (kind, bars 1-based ascending unique, tracks) and `contextFindingKindName` per data-model.md

## Phase 2: Foundational

- [X] T002 Implement `contextOf(const Snapshot&, const edit::ScopedProposal&, readTracks)` in src/workspace/stale_proposal.cpp ("scopeTracks (StableId list, ascending), begin, end (Tick, [begin, end))")

## Phase 3: User Story 1 - a proposal knows what it read (P1)

- [X] T003 [US1] Implement `contextFindings(base, head, context)` in src/workspace/stale_proposal.cpp: chords per overlapped bar (start, duration, symbol, root, pitch classes, bass), key and key changes, meter and tempo, section boundaries (FR-007 bars), scope tracks and read tracks by note start tick in [begin, end); labels and names ignored (FR-004); sorted by kind then first bar
- [X] T004 [US1] Implement `describeFindings` ("chords bars 9-12; key bars 1") with bar runs compressed, in src/workspace/stale_proposal.cpp
- [X] T005 [US1] Implement `checkProposalContext(service, context, branch)` (ws.proposal.base when the base is missing or its token differs; head unmoved -> empty) and `acceptWithContext(service, proposal, context, branch, caller)` (findings -> ws.proposal.context_stale before any write; else acceptScopedProposal) in src/workspace/stale_proposal.cpp
- [X] T006 [US1] Core check tests/core_standalone/workspace_proposal_context_check.cpp: rev 3 bass proposal bars 9-16, rev 4 chords rewritten bars 9-12 -> finding `chords` bars 9..12 and refusal naming "chords bars 9-12", version count unchanged; also key change and moved section boundary findings; chord change outside range -> none; missing base or wrong token -> ws.proposal.base; a base on another branch compared the same way (FR-008)

## Phase 4: User Story 2 - an unrelated change is not a context change (P1)

- [X] T007 [US2] In the same check: rev 4 renames the drum track only (and a section label) -> 0 findings and acceptWithContext reaches the service (refused only with ws.service.stale since the head moved, never ws.proposal.context_stale); head unmoved -> 0 findings and accepted

## Phase 5: Polish

- [X] T008 Register `core.workspace_proposal_context` in tests/workspace/CMakeLists.txt (pattern "workspace_proposal_context_check: OK")
- [ ] T009 Build and run the check, the `^core\.regen_scope` tests and `^(governance|docs)\.` through the build/test token (after the quiet window ends)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006/T007 -> T008 -> T009. MVP: US1.
