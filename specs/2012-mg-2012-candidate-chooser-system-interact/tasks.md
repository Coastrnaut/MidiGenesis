# Tasks: Diverse candidate archive

**Tests**: requested by the ledger. A task is ticked only after it was built and run.

## Phase 1: Setup

- [X] T001 Register `backlog.cap_0437.ac01_choose_diverse_candidate_archive` in tests/candidate_comparison.cmake

## Phase 2: User Story 1 and 2 (P1)

- [X] T002 [US1] Write `chooseDiverseArchive` in include/midigenesis/orchestration/candidate_archive.h and src/orchestration/candidate_archive.cpp: threshold "0..1, default 0.8", greedy in order, reasons `similar` / `not_draft` / `content` (FR-001..FR-006)
- [X] T003 [US1] Write tests/core_standalone/candidate_archive_check.cpp: six candidates with two near-copy pairs, pairwise check, reasons, threshold 1, determinism, empty list, bad threshold, unknown record, no writes, 100 candidates in under one second (SC-001, SC-004)
- [X] T004 [US2] Extend the check: each member opens on its draft branch with the record's hash; a candidate whose branch was moved is left out with `content` (SC-002)

## Phase 3: Proof

- [X] T005 Build and run the test, candidate_browser_check, candidate_branch_promotion_check and the diversity tests
- [X] T006 Planted fault: the diversity step skipped; record the failing line in evidence/results.md (SC-003)

## Dependencies and order

T001 → T002 → T003 → T004 → T005 → T006. US1 and US2 share one function and one test file, so nothing runs in parallel.
MVP: T001-T004 (both stories are P1).

## Phase 4: Convergence

- [X] T007 Cover the no-fingerprint edge case in tests/core_standalone/candidate_archive_check.cpp: on a song without notes, two candidates of three notes each are kept once (the second left out as similar) per Spec Edge Cases (partial)
