# Tasks: MG-282 Campaign improvements

**Input**: Design documents from `specs/282-mg-282-campaign-improvements/`
**Tests**: requested (test-first)

## Phase 1: Setup

- [X] T001 Record existing scope (MG-129 unchanged, MG-091, MG-281, project files), decisions and register sources in specs/282-mg-282-campaign-improvements/research.md (FR-010)

## Phase 2: Foundational

- [X] T002 Declare CampaignStage, JobBudget ("population 0 | 2..256", "generations 0 | 1..1000", "refineProposals 0..100 000", "maxNotes 1..50 000 000", "wallSeconds >= 0"), StagedJob ("id 1-64 chars [A-Za-z0-9._-], unique"), StagedCampaignConfig ("1..256 jobs", "finalists 1..64"), LineageEntry, StagedJobResult, StagedCheckpoint, StagedOptions, Finalist, FinalistManifest, StagedReport and the contract API in include/midigenesis/evolution/staged_campaign.h (FR-001..FR-009)
- [X] T003 Write tests/unit/test_staged_campaign.cpp before the implementation (3-job campaign, population 4, 2 generations, 12-bar forms; job 3 with refine budget 0)
- [X] T004 Build the test against the missing implementation and record .autonomy/evidence/MG-282/red-phase-build.log

## Phase 3: User Story 1 - Resume matches the baseline (P1)

- [X] T005 [US1] Test slots `uninterruptedBaseline`, `interruptedAndResumedMatchBaseline` (stage limit 1, then 3 per session), `cancelledAndResumedMatchBaseline` (cancel after lineage entry 5) in tests/unit/test_staged_campaign.cpp (FR-005, FR-006, SC-001)
- [X] T006 [US1] Implement config validation/serialization, the four stages reading inputs from artifacts, atomic artifact writes, session stop conditions, run and resume in src/evolution/staged_campaign.cpp (FR-001, FR-002, FR-005, FR-006, FR-010)

## Phase 4: User Story 2 - Lineage (P1)

- [X] T007 [US2] Test slot `tamperDetection` (truncated checkpoint, broken chain with recomputed integrity, edited stage artifact) in tests/unit/test_staged_campaign.cpp (FR-004, FR-009, SC-002)
- [X] T008 [US2] Implement lineage entries, entry hashing, checkpoint integrity, chain verification and artifact verification on resume in src/evolution/staged_campaign.cpp (FR-004, FR-005)

## Phase 5: User Story 3 - Per-job budgets (P2)

- [X] T009 [US3] Test slots `perJobBudgets` and `configErrors` in tests/unit/test_staged_campaign.cpp (FR-003, FR-007, FR-009, SC-003)
- [X] T010 [US3] Implement budget overrides, the note cap with `job_over_budget` failure entries and budget validation in src/evolution/staged_campaign.cpp (FR-003, FR-007)

## Phase 6: User Story 4 - Finalists (P2)

- [X] T011 [US4] Finalist assertions in `uninterruptedBaseline` and export errors in `configErrors` in tests/unit/test_staged_campaign.cpp (FR-008, SC-004)
- [X] T012 [US4] Implement exportFinalists (rank by score then id, MIDI copies, manifest with lineage sequence and quality note) and automatic export on completion in src/evolution/staged_campaign.cpp (FR-008)

## Phase 7: Polish

- [X] T013 [P] Add a staged campaigns section to docs/evolution/mutation-catalog.md and an MG-282 note to docs/research/round2-musical-intelligence.md
- [X] T014 Verify: configure, build Debug and Release, ctest Release `staged_campaign|campaign|evol|metric|protocol`, core-only build and `staged_campaign|core` tests; save .autonomy/evidence/MG-282/feature-check.log
- [X] T015 Tick tasks and commit `feat(mg-282): ...` with the evidence logs

## Dependencies

T001 -> T002 -> T003 -> T004 -> T006 -> T008 -> T010 -> T012 -> T014 -> T015; test slots are written in T003; T013 parallel.

## Parallel example

T013 (docs) alongside T006..T012.

## Implementation strategy

MVP = US1 + US2 (resumable stages with lineage); US3 and US4 complete the feature in the same commit.
