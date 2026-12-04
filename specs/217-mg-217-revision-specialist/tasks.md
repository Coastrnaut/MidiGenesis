# Tasks: MG-217 Revision specialist

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/revision-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/revision_specialist.h per contracts/revision-api.md: `RevisionGuard (named to avoid the MG-205 melody RevisionConstraints)` (maxRegression "finite, >= 0, default 0.02", objectives, protectTracks), `RevisionRequest` (maxFindings "1..16", candidatesPerFinding "1..8"), `RevisionCandidate`, `RevisionRejection`, `RevisionError` (orch.revision.bad_request, orch.revision.no_findings, orch.revision.infeasible), `RevisionResult`, `proposeRevisions`, `revisionProposal` (FR-001..FR-007)

## Phase 2: User Story 1 - Minimal patches (P1)

- [X] T002 [US1] Write failing tests in tests/unit/test_orch_revision.cpp: `roleProfile`, `minimalPatches` (each patch is one regenerate_phrase of its track; independent recount: nothing outside the window changed; independent re-localization: |deviation| smaller and equal to the reported value; plan engines unchanged; fronts non-decreasing), `reportsChanges` (counts equal an independent diffProjects; rationale names the finding), `deterministic`, `badRequests` (maxFindings 0, 9 patches per finding, unknown finding id, negative tolerance, unregistered objective, failed critique -> bad_request; empty critique -> no_findings) (FR-001, FR-002, FR-004, FR-006, FR-007, SC-001, SC-004)

## Phase 3: User Story 2 - Reject regressions (P1)

- [X] T003 [US2] Write failing test `rejectsRegressions` in tests/unit/test_orch_revision.cpp: take the first unguarded patch, find a metric it changes, pin that metric with a Target band at its current value and tolerance 0, rerun on the same finding: the same seed is rejected with "regresses <metric>", and every kept patch leaves the metric unchanged (independent recomputation) (FR-003, SC-002)

## Phase 4: User Story 4 - Protect user intent (P1)

- [X] T004 [US4] Write failing tests `lockedUntouched` (a note locked inside the first patch window survives every patch, staging and approval; a locked track gets no patch) and `protectedAndTrackWide` (protecting both tracks -> orch.revision.infeasible with "protected" skips; a track-wide finding is skipped as "track-wide") in tests/unit/test_orch_revision.cpp (FR-005, SC-003)

## Phase 5: User Story 3 - Variants and proposals (P2)

- [X] T005 [US3] Write failing test `proposalThroughState` (author revision_specialist; nothing before approval; approved revision equals the dry run) in tests/unit/test_orch_revision.cpp (FR-004, FR-006)
- [X] T006 Add a revision step to tests/core_standalone/orchestration_check.cpp (critic findings of a compiled plan produce a bounded result whose first patch stages)
- [X] T007 Record the failing build to .autonomy/evidence/MG-217/red-phase-build.log
- [X] T008 Implement src/orchestration/revision_specialist.cpp per spec Clarifications and add the `revision_specialist` profile to src/orchestration/role.cpp

## Phase 6: Polish

- [X] T009 [P] Write docs/orchestration/revision-specialist.md and add the MG-217 note to docs/research/round2-musical-intelligence.md
- [X] T010 Run the native checks (Debug and Release builds, Release ctest orch subset, core-only build and tests, research check) and save .autonomy/evidence/MG-217/feature-check.log (SC-004)
- [X] T011 Commit `feat(mg-217): ...` without attribution trailers

## Dependencies

T001 -> T002..T006 -> T007 red build -> T008 -> T009..T011.

## Parallel opportunities

T009 alongside T010 preparation.

## Implementation strategy

MVP = US1 + US2 + US4 (minimal, non-regressing, lock-respecting patches); then variant comparison and proposals.

## Phase 7: Convergence

- [X] T012 Align specs/217-mg-217-revision-specialist/spec.md Clarifications Q1 with the implemented selection: without requested ids, track-wide findings are skipped (listed) before maxFindings applies, so the bound counts only findings with a bar window per spec Clarifications Q1 (contradicts)

## Follow-up: what the reviser is (research mismatch item 12, 2026-12-03)

Documentation fix after the gate; spec.md and plan.md are unchanged.

- [X] T013 Document that the reviser is deterministic seeded regeneration (generate and test), not located note repair; the finding's deviation is relative to the piece's own median (MG-272), not a brief constraint; the critic lists intent constraints as an input but does not evaluate them: docs/orchestration/revision-specialist.md "What the reviser is, and what it is not", docs/orchestration/critique-iteration.md, docs/guides/ai-composer.md, header comments in revision_specialist.h and critique_iteration.h
