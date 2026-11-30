# Tasks: MG-281 Critic-guided evolution

**Input**: Design documents from `specs/281-mg-281-critic-guided-evolution/`
**Tests**: requested (test-first)

## Phase 1: Setup

- [X] T001 Record existing scope (MG-277, MG-272, MG-280), decisions and register sources S049, S050, S062, S063 in specs/281-mg-281-critic-guided-evolution/research.md (FR-011)

## Phase 2: Foundational

- [X] T002 Declare CritiqueArea, CritiqueFinding ("id non-empty unique <= 64 chars", "severity [0,1]", "text <= 500 chars", "bars >= 1"), Critique ("0..64 findings", source offline|mock|model), LocalizedOperator, FindingRejection, OperatorPlan, OfflineCriticConfig, CriticSearchConfig ("budget 1..100 000", "1..64 seeds"), SearchRun, AblationReport and the API of the contract in include/midigenesis/evolution/critic_guided.h (FR-001..FR-010)
- [X] T003 Write tests/unit/test_critic_guided.cpp before the implementation (8-bar fixture with lead leaps concentrated in bars 4-5, locked bass track, objective = negative excess leap size in the lead)
- [X] T004 Build the test against the missing implementation and record .autonomy/evidence/MG-281/red-phase-build.log

## Phase 3: User Story 1 - Critique to localized operators (P1)

- [X] T005 [US1] Test slots `parsesValidCritique`, `rejectsMalformedCritique`, `schemaPublished`, `convertsFindingsToOperators`, `rejectsUnusableFindings`, `offlineCriticDeterministic` in tests/unit/test_critic_guided.cpp (FR-001..FR-004, SC-004)
- [X] T006 [US1] Implement critique JSON parsing/serialization, JSON schema, area-to-family mapping, conversion with rejections and the offline critic from localizeMetric in src/evolution/critic_guided.cpp (FR-001..FR-004)

## Phase 4: User Story 2 - Equal-budget ablation (P1)

- [X] T007 [US2] Test slots `equalBudgetsAndDeterminism`, `guidedBeatsRandomOnReferenceFixture`, `locksPreserved`, `typedErrorsAndCancellation` in tests/unit/test_critic_guided.cpp (FR-005..FR-007, FR-009, FR-010, SC-001..SC-003)
- [X] T008 [US2] Implement the shared proposal loop, critiqueGuidedSearch, randomMutationSearch, runCriticAblation and ablationToJson in src/evolution/critic_guided.cpp (FR-005..FR-007, FR-009..FR-011)

## Phase 5: User Story 3 - Provider separation (P2)

- [X] T009 [US3] Test slot `providerResultsSeparated` (offline -> "not run"; mock labelled protocol test, not in real-provider section; model -> real-provider section with provider and model) in tests/unit/test_critic_guided.cpp (FR-008, SC-005)
- [X] T010 [US3] Implement the offline vs real-provider report sections and labels in src/evolution/critic_guided.cpp (FR-008)

## Phase 6: Polish

- [X] T011 [P] Add a critic-guided evolution section to docs/evolution/mutation-catalog.md and an MG-281 note to docs/research/round2-musical-intelligence.md
- [X] T012 Verify: configure, build Debug and Release, ctest Release `critic_guided|evol|metric|protocol`, core-only build and `critic_guided|core` tests; save .autonomy/evidence/MG-281/feature-check.log
- [X] T013 Tick tasks and commit `feat(mg-281): ...` with the evidence logs

## Dependencies

T001 -> T002 -> T003 -> T004 -> T006 -> T008 -> T010 -> T012 -> T013; T005/T007/T009 are written in T003; T011 parallel.

## Parallel example

T011 (docs) can run alongside T006..T010 (code).

## Implementation strategy

MVP = US1 (conversion); US2 delivers the acceptance ablation; US3 completes provider separation. One commit.
