# Tasks: MG-212 Expression specialist

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/expression-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/expression_specialist.h per contracts/expression-api.md: `ExprShape` (phrase_arch, crescendo, diminuendo, metric_accent, cadence_ritardando, articulation_contrast), `exprShapeName`, `exprShapeFromName`, `expressionWeight`, `ExprProfile`, `ExprFinding`, `ExprOptions` (maxFindings 500), `ExprReview`, `ExprRequest` (depth "1..40" default 16, maxShift "1..PPQ/4", 0 = PPQ/12), `ExprCandidate`, `ExprResult`, `analyseExpression`, `proposeExpression`, `expressionProposal`, `expressionReviewToJson` (FR-001..FR-007)
- [X] T002 Declare `detail::planDryRun(base, plan, seed)` in src/orchestration/specialist_util.h (compile the revised plan over the base score like MG-202 staging; lock invariant)

## Phase 2: User Story 1 - Expression review (P1)

- [X] T003 [US1] Write failing tests in tests/unit/test_orch_expression.cpp: `roleProfile`, `shapeNamesAndWeights` (names round-trip; weights 3/2/1/0 in 4/4 and 3/4), `velocityJitterFound` (alternating 90/70 on a 128-tick pulse -> expr.velocity_jitter with the bar of the first reversal; oracle recount of the reversal ratio equals the profile), `timingJitterFound` (onsets alternating +6/-6 ticks -> expr.timing_jitter), `structuredNotJitter` (smooth crescendo and a strong-weak eighth-note accent pattern -> no jitter finding), `flatAndClipped` (constant velocity -> expr.flat_dynamics info; a 127 -> expr.clipped), `shortSectionNotJudged` (7 onsets -> no jitter or flat finding), `noTracks` (orch.expr.no_tracks) (FR-001, SC-002)

## Phase 3: User Story 2 - Deterministic bounded shapes (P1)

- [X] T004 [US2] Write failing tests in tests/unit/test_orch_expression.cpp: `velocityShapesRemoveJitter` (each of phrase_arch, crescendo, diminuendo, metric_accent on the jittery planned phrase: applied plan revision has no velocity-jitter finding; oracle: pitch and order unchanged, |velocity - pre-shaping mean| <= depth/2, velocities 1..127), `ritardandoBounded` (only last-bar onsets move, each by 0..maxShift, order kept, every note inside the section), `articulationContrast` (short notes staccato, long notes legato where supported; velocities and timing unchanged), `neverIncreasesJitter` (jitter of the changed property after <= before for every candidate; unchanged properties identical), `deterministicAndSeedFree` (two requests and a different ctx.seed give identical candidates and plans), `outsideUnchanged` (notes of other sections and tracks unchanged), `energyRanking` (rising energy: crescendo ranks above diminuendo), `badRequests` (unknown shape/track/section, drum track, depth 0 and 41, maxShift above PPQ/4) (FR-002..FR-004, SC-001..SC-003)

## Phase 4: User Story 3 - Locks and proposals (P2)

- [X] T005 [US3] Write failing tests `lockedBarsKept` (bar with a locked note listed in keptBars and unchanged; other bars shaped), `lockedRefused` (track and section -> orch.expr.locked), `proposalThroughState` (plan revision authored expression_specialist; nothing before approval; approved notes equal the candidate's notes) in tests/unit/test_orch_expression.cpp (FR-005, FR-006, SC-004)

## Phase 5: User Story 4 - Commentary (P3)

- [X] T006 [US4] Write failing test `providerCommentary` (mock labelled; bad answer falls back; offline JSON stable) in tests/unit/test_orch_expression.cpp (FR-007)
- [X] T007 Add an expression step to tests/core_standalone/orchestration_check.cpp (weights; review; a crescendo candidate stages)
- [X] T008 Record the failing build to .autonomy/evidence/MG-212/red-phase-build.log
- [X] T009 Implement `detail::planDryRun` in src/orchestration/specialist_util.cpp and src/orchestration/expression_specialist.cpp per spec Clarifications (profiles, reversal jitter, shapes, runs, exact patches, dry run with outside/inside equality, ranking); add the `expression_specialist` profile to src/orchestration/role.cpp

## Phase 6: Polish

- [X] T010 [P] Write docs/orchestration/expression-specialist.md (measures, shapes, bounds, application path, sources S026/S027) and add the MG-212 note to docs/research/round2-musical-intelligence.md
- [X] T011 Run the native checks (Debug and Release builds, Release ctest orch subset, core-only build and tests) and save .autonomy/evidence/MG-212/feature-check.log (SC-004)
- [X] T012 Commit `feat(mg-212): ...` without attribution trailers

## Dependencies

T001, T002 -> T003..T007 -> T008 red build -> T009 -> T010..T012.

## Parallel opportunities

T010 alongside T011 preparation.

## Implementation strategy

MVP = US1 + US2 (jitter review and bounded shapes); then locks/proposals and commentary.
