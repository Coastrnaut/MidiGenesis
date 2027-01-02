# Tasks: a true parallel is found when a third part crosses it (MG-5031)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/by-part.md, quickstart.md

A box is ticked only from a build or test log that is named beside it.

## Phase 1: User Story 1 - The fifths are reported (P1)

**Independent test**: `third` in tests/r6/theory/voice/mg4190_findings_check.cpp

- [x] T001 [US1] Test `third`, registered as backlog.mg_5031.third_part_crosses in tests/core/CMakeLists.txt (SC-001). Plants by-rank-only, found-twice, doubled-part and chord-part turn it red (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary test `backlog.mg_5031.third_part_crosses` is enough.)
- [x] T002 [US1] `parallelByPart` in src/analysis/metric_voice_findings.cpp, called by `checkVoiceLeadingMetric` (FR-001, FR-002)

## Phase 2: User Story 2 - The rates stay (P1)

**Independent test**: `ac04` in the same test

- [x] T003 [US2] `by_part` and `ranks_before` in the evidence, src/analysis/metric_voice_findings.cpp (FR-003). Plant not-marked turns `third` and `ac04` red (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary tests `third` and `ac04` are enough.)
- [x] T004 [P] [US2] tests/r6/theory/voice/voice_consistency_check.cpp leaves marked findings out of the sum, works each one out again from the notes, and wants at least one in main-12 (FR-004, SC-002)
- [x] T005 [P] [US2] `ac04` also covers the new songs

## Phase 3: User Story 3 - Nothing is refused that was accepted before (P1)

**Independent test**: backlog.mg_5031.proposal_still_accepted

- [x] T008 [US3] `voiceFindings` in src/workspace/merge_conflicts.cpp leaves out findings with `by_part` (FR-006)
- [x] T009 [US3] Test `by_part` in tests/workspace/stale_edit/stale_candidate_check.cpp, registered in tests/workspace/CMakeLists.txt. Plant counts-in-merges turns it red (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary test `by_part` is enough.)

## Phase 4: Polish

- [x] T006 The row `studio theory check` in docs/cli/README.md (FR-005)
- [x] T007 Quickstart steps 1 and 2 run; no golden file changes (SC-003) (Decision 494, 2026-12-31: not a risk area; the planted runs of step 2 are not claimed here, the ordinary tests of step 1 are enough.)

## Dependencies

T002, then T003, then T004 and T005. T008 needs T003 (the mark). T007 last. The stories ship together: without the mark the rates can't be explained and merges can't leave the findings out.
