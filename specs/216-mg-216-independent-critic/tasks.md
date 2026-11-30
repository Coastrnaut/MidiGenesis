# Tasks: MG-216 Independent critic

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/critic-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/independent_critic.h per contracts/critic-api.md: `CriticInput` (context "at most 8 entries of at most 2000 bytes"), `criticInputFrom`, `claimsListening`, `CriticOptions` (flagThreshold "(0, 1]", maxFindings "1..64"), `defaultCriticMetrics`, `CriticFinding` (kind "bar | track | phrase", id at most 64 characters, text and suggestion at most 500), `CriticUnknown`, `CriticReport` (errors orch.critic.bad_options, orch.critic.empty_score), `critique`, `criticReportToJson`, `toCritique` (FR-001..FR-007)

## Phase 2: User Story 1 - Bar-level findings (P1)

- [X] T002 [US1] Write failing tests in tests/unit/test_orch_critic.cpp: `roleProfile` (independent_critic, proposes no change), `barLocalized` (hand-built leap bar flagged at bar 5 only, value below typical, 4 supporting notes, melody_specialist; independent recount of stepwise shares), `structuredActionable` (every field present on the MGL fixture, registered role, severity order), `badOptions` (unregistered/duplicate metric, threshold 0, maxFindings 0, 9 context entries -> bad_options; empty score -> empty_score), `deterministicBounded` (FR-001, FR-002, SC-001, SC-002)

## Phase 3: User Story 2 - Honest critique (P1)

- [X] T003 [US2] Write failing tests `unknownsReported` (harmony.chord_tone_ratio on a chordless score -> unknown, no finding), `noListeningClaims` (no finding text, suggestion or summary passes claimsListening; basis says no audio; detector positives and negatives) in tests/unit/test_orch_critic.cpp (FR-003, FR-004, SC-003)

## Phase 4: User Story 3 - Independence (P1)

- [X] T004 [US3] Write failing tests `independence` (critique after an approved change with a marker rationale == critique of the same score in a fresh snapshot; marker absent; inputs = score, intent constraints) and `explicitContext` (findings unchanged; inputs list explicit context (1)) in tests/unit/test_orch_critic.cpp (FR-005, SC-004)

## Phase 5: User Story 4 - Interoperable critique (P2)

- [X] T005 [US4] Write failing tests `critiqueSchema` (toCritique validates with evo::critiqueFromJson; operators + rejections cover every finding) and `lockedMarked` (locked track -> finding locked, text says so) in tests/unit/test_orch_critic.cpp (FR-006)

## Phase 6: User Story 5 - Commentary (P3)

- [X] T006 [US5] Write failing test `providerCommentary` (mock labelled; listening claim falls back to offline with the reason) in tests/unit/test_orch_critic.cpp (FR-004, FR-007)
- [X] T007 Add a critic step to tests/core_standalone/orchestration_check.cpp (a critique of a compiled plan is bounded, honest and converts to a valid critique)
- [X] T008 Record the failing build to .autonomy/evidence/MG-216/red-phase-build.log
- [X] T009 Implement src/orchestration/independent_critic.cpp per spec Clarifications and add the `independent_critic` profile (proposesChanges false) to src/orchestration/role.cpp

## Phase 7: Polish

- [X] T010 [P] Write docs/orchestration/independent-critic.md and add the MG-216 note to docs/research/round2-musical-intelligence.md
- [X] T011 Run the native checks (Debug and Release builds, Release ctest orch subset, core-only build and tests, research check) and save .autonomy/evidence/MG-216/feature-check.log (SC-004)
- [X] T012 Commit `feat(mg-216): ...` without attribution trailers

## Dependencies

T001 -> T002..T007 -> T008 red build -> T009 -> T010..T012.

## Parallel opportunities

T010 alongside T011 preparation.

## Implementation strategy

MVP = US1 + US2 (honest bar-level findings); then independence, interoperability and commentary.

## Phase 8: Convergence

- [X] T013 Record in specs/216-mg-216-independent-critic/plan.md and quickstart.md that the hand-built fixture uses eight eighth notes per bar (MG-272 bar slices with four quarter notes are unknown) and that the leap bar therefore has 8 supporting notes per T002 (partial)
