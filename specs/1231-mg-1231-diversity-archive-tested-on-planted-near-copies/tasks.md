# Tasks: Diversity archive tested on planted near-copies (MG-1231)

**Input**: Design documents from `specs/1231-mg-1231-diversity-archive-tested-on-planted-near-copies/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/archive-explanation.md

**Tests**: requested (every AC names `core.r8_archive_near_copies` with a planted failure).

## Phase 1: Setup

- [ ] T001 Register `core.r8_archive_near_copies` (pass regex `r8_archive_near_copies_check: OK`) in tests/core/CMakeLists.txt, source tests/core_standalone/r8_archive_near_copies_check.cpp

## Phase 2: Foundational

- [ ] T002 Add `ArchiveDecision {index, id, decision ("kept" | "merged" | "archive_full" | "all_unknown"), mergedInto (optional input index, set only for merged), distance (RMS to mergedInto, 0 otherwise)}` and `RankingResult::archiveDecisions` (rank order) to include/midigenesis/analysis/ranking.h
- [ ] T003 Record one decision per ranked candidate in the archive loop of `rankCandidates` in src/analysis/ranking.cpp (merged: the first archived candidate closer than archiveMinDistance and that distance; archive_full after the archive is full; all_unknown when every objective is unknown) without changing `archive`, `ranked` or rankingJson
- [ ] T004 Add `ArchiveMergeOptions {nearCopyThreshold = 0.8 in (0,1], unitSteps = 4 >= 1}`, `ArchiveMergeExplanation`, `ArchiveClassRate`, `ArchiveMergeReport` and `explainArchiveMerges(const RankingResult&, double archiveMinDistance, const std::vector<NamedComposition>&, const std::map<std::string, std::string>& classOf, const ArchiveMergeOptions&)` to include/midigenesis/analysis/diversity.h

## Phase 3: User Story 1 - The archive says why a musically distinct candidate was dropped (P1)

**Goal**: inversion merge reason `objective_vector_close` with explanation text. **Test**: case `inversion`.

- [ ] T005 [US1] Implement `explainArchiveMerges` in src/analysis/diversity.cpp: one entry per ranked candidate; for merged entries fingerprint both compositions (invariantFingerprint, unitSteps, top voice), Jaccard similarity when both known, reason `near_copy` (>= threshold) else `objective_vector_close`, texts per contracts/archive-explanation.md, disclaimer kSimilarityDisclaimer; bad options -> `originality.bad_options`
- [ ] T006 [US1] In tests/core_standalone/r8_archive_near_copies_check.cpp plant melody M (12 notes) and its inversion with equal objective vectors; assert both listed (one kept, one merged into it), reason `objective_vector_close`, text contains "objective vectors are close" and the similarity is below 0.8; planted failure: the bare decision (MG-274 result without reason/text) fails the same validator

## Phase 4: User Story 2 - A transposed copy is reported as a near-copy drop (P1)

**Goal**: transposed copy (+5) merged as `near_copy`, similarity 1.0. **Test**: case `transposition`.

- [ ] T007 [US2] In the same check assert the transposed copy is merged with reason `near_copy` and similarity 1.0; planted failure: archiveMinDistance 0 keeps both, so no near-copy drop is reported (detected)

## Phase 5: User Story 3 - Per-class keep and drop rates (P2)

**Goal**: per-class table on the planted set. **Test**: case `classes`.

- [ ] T008 [US3] Compute `classes` (label ascending; total, kept, dropped, notConsidered, keepRate = kept/total, dropRate = dropped/total; `unlabelled` default) in src/analysis/diversity.cpp
- [ ] T009 [US3] In the same check plant 3 originals x (transposition, jitter, re-voicing) + 3 distinct melodies, objective vectors within the archive distance, archive size large enough; assert rows add up, every transposition drop is near_copy, every distinct drop is objective_vector_close; print the table (jitter and re-voicing measured, not asserted); also a candidate without composition -> similarity unknown, reason objective_vector_close

## Phase 6: Polish

- [ ] T010 Build Release (build token) and run `core.r8_archive_near_copies` plus `ranking|diversity|originality|r6_chebyshev` regressions; record in specs/1231-mg-1231-diversity-archive-tested-on-planted-near-copies/evidence.md

## Dependencies

T001; T002 -> T003; T004 -> T005 -> T008; T006, T007, T009 need T003 and T005/T008 (one check file, sequential); T010 last.

## Parallel opportunities

T002/T003 (ranking files) and T004 (diversity header) touch different files [can proceed side by side].

## Implementation strategy

MVP = US1 (merge reason); US2 completes the near-copy distinction; US3 adds measurable rates.
