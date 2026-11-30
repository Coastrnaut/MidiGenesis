# Tasks: MG-270 Originality and diversity

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare the API of contracts/diversity-api.md (`InvariantFingerprint`, `invariantFingerprint`, `FingerprintComparison`, `compareFingerprints`, `ReferencePiece`, `DiversityOptions`, `BatchItemResult`, `BatchDiversityReport`, `analyzeBatchDiversity`, `kSimilarityDisclaimer`) in include/midigenesis/analysis/diversity.h (FR-001, FR-002)

## Phase 2: Foundational

- [X] T002 Add `metric_tool diversity` (batch = 7 reference fixtures + c_major_song transposed +3 + c_major_song with all ticks doubled; references = c_major_song, syncopated_expressive, dissonant_cluster, reference_trance with provenance "project:fixture:<name>"; prints units per item as token tuples, pairwise similarities, nearest/duplicate per item, duplicate rate, coverage) in tests/tools/metric_tool.cpp (FR-006)

## Phase 3: User Story 1 - Invariant matching (P1)

**Independent test**: M vs M+5 / M augmented x2 / M under 90 BPM -> 1 with located matches; half overlap -> 7/31 with matches only in notes 0..11; unrelated -> 0; disclaimer present.

- [X] T003 [US1] Write failing tests `transpositionInvariant`, `tempoInvariant` (tick doubling and tempo map), `halfOverlap`, `unrelated`, `matchLocations`, `disclaimer` in tests/unit/test_diversity.cpp using original synthetic melodies only (FR-001, FR-004, SC-001, SC-004)
- [X] T004 [P] [US1] Add the diversity section (own skyline lines, steps "interval clamped -12..12, rhythm class round(2 log2 ratio) clamped -6..6", 4-step units as tuples, Jaccard, nearest neighbor, duplicates >= 0.8, strict coverage) to tests/oracles/metric_family_oracle.py, comparing with `metric_tool diversity` (FR-006)

## Phase 4: User Story 2 - Batch diversity (P1)

**Independent test**: batch of 5 with two transposed copies -> duplicate rate 2/5, copies' nearest distance 0; all-distinct batch -> 0; coverage of 3 references -> 1/3.

- [X] T005 [US2] Write failing tests `batchDuplicates`, `nearestNeighbors`, `coverage` in tests/unit/test_diversity.cpp (FR-002, SC-002)

## Phase 5: User Story 3 - Provenance and unknowns (P2)

- [X] T006 [US3] Write failing tests `unapprovedReferenceRefused` ("originality.unapproved_reference"), `badOptions` ("originality.bad_options"), `shortAndDrumsUnknown`, `singleItemBatch`, `fewReferences`, `screenOriginalityUnchanged` (MG-085 values on a fixed fixture) in tests/unit/test_diversity.cpp (FR-003, FR-005, FR-007)
- [X] T007 Record the failing build to .autonomy/evidence/MG-270/red-phase-build.log
- [X] T008 Implement src/analysis/diversity.cpp: skyline lines per pitched track (duration > 0, top note per onset), steps, units (unitSteps default 4), occurrences with note ids, Jaccard/containment/distance with unknown on empty fingerprints, batch nearest neighbors, duplicates (threshold 0.8), coverage (k = 1, strict ball or distance 0), provenance check ("original", "project:fixture:", "project:output:"), option validation, disclaimer (FR-001..FR-005, FR-008)

## Phase 6: Polish

- [X] T009 Add the originality and diversity section to docs/metrics/round2-families.md (definitions, fixtures, what it cannot say, disclaimer; registry unchanged)
- [X] T010 Run native gates (Debug, Release, core-only) incl. core.metric_baseline, benchmark.round1_baseline, oracle.metric_families; save logs under .autonomy/evidence/MG-270/ (FR-006, FR-007, SC-003)
- [X] T011 Commit `feat(mg-270): ...` without attribution trailers

## Dependencies

T001 -> T002 -> tests T003/T005/T006 -> T007 red build -> T008 -> polish.

## Parallel opportunities

T004 alongside T003 (different files).

## Implementation strategy

MVP = US1 invariant matching; then batch statistics; then provenance and unknown paths.

## Phase 7: Convergence

- [X] T012 Add test `clampingAndRepeats` (a 19-semitone leap gives the same unit as a 12-semitone leap; an IOI ratio of 16 gives rhythm class 6 like 8; a melody stated twice keeps 19 units with 2 occurrences each) in tests/unit/test_diversity.cpp per Spec Edge Cases (partial)
- [X] T013 Add test `accompanimentTrack` (M carried by a Bass track under an unrelated Lead: similarity with M is reported and every match occurrence names track 1) in tests/unit/test_diversity.cpp per Spec Edge Cases (partial)
