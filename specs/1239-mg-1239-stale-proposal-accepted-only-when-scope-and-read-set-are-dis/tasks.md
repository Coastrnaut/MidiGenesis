# Tasks: Stale proposal accepted only when scope and read set are disjoint (MG-1239)

**Input**: spec.md, plan.md, data-model.md, contracts/disjoint-accept.md, research.md

## Phase 1: Setup

- [X] T001 Declare `SemanticCheck` ("status: passed | not_needed", findings, rules "merge_semantic", baseRevision, headRevision), `DisjointAccept` (commit, check, placed), `placeOnHead`, `acceptIfDisjoint` and `semanticCheckJson` in include/midigenesis/workspace/stale_proposal.h

## Phase 2: Foundational

- [X] T002 Implement `placeOnHead` in src/workspace/stale_proposal.cpp: scope tracks' head notes starting in [begin, end) replaced by the proposal result's; ids kept unless used on the head (then allocated); missing scope track -> ws.proposal.context_stale (FR-003, FR-006)

## Phase 3: User Story 1 - keep a proposal when only unrelated music moved (P1)

- [X] T003 [US1] Implement `acceptIfDisjoint` in src/workspace/stale_proposal.cpp: token mismatch -> ws.proposal.base; unmoved head -> acceptScopedProposal with check not_needed; else context check, placement, semantic check, commit against the head token with declared scope (FR-001, FR-002, FR-005, FR-007)
- [X] T004 [US1] Implement `semanticCheckJson` in src/workspace/stale_proposal.cpp (`status`, `findings`, `rules`, `base_revision`, `head_revision`)
- [X] T005 [US1] Core check tests/core_standalone/workspace_stale_accept_check.cpp: drums bars 1-8 edited in the next version -> accepted, new version's bass bars 9-16 = proposal, drums = head, check passed, findings 0; plain acceptance of the same proposal still ws.service.stale; unmoved head -> not_needed

## Phase 4: User Story 2 - refuse when the read context changed (P1)

- [X] T006 [US2] In the same check: chords bars 9-12 rewritten -> ws.proposal.context_stale naming "chords bars 9-12"; bass changed inside bars 9-16 -> refused naming the scope track; version count unchanged

## Phase 5: User Story 3 - refuse when the placement breaks the head (P1)

- [X] T007 [US3] Implement the semantic refusal message (kind, bar, track names) in src/workspace/stale_proposal.cpp (FR-004)
- [X] T008 [US3] In the same check: a lead lowered under bars 9-16 so the placed bass crosses it -> ws.proposal.semantic naming register_collision; version count unchanged

## Phase 6: Polish

- [X] T009 Register `core.workspace_stale_accept` in tests/workspace/CMakeLists.txt (pattern "workspace_stale_accept_check: OK")
- [ ] T010 Build and run the check with core.workspace_proposal_context, `^core\.regen_scope` and `^(governance|docs)\.` through the build/test token (after the quiet window ends)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T006 after T003; T007 -> T008; T009 -> T010. MVP: US1.
