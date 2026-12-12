# Tasks: Citation check drops the old docs/pdf fallback

**Input**: Design documents from `specs/3453-mg-3453-citations-pdf-dir-fallback-removal/`

**Prerequisites**: plan.md, spec.md, research.md

**Tests**: named per task; no build and no CTest run by this agent.

## Phase 1: User Story 1 - One default place for cached papers (P1)

- [ ] T001 [US1] Add a case to the cache group of `tests/r6/paper/citations/test_citations.py` that the default is exactly `docs/lab/pdf`; see it fail on the old code (FR-001, FR-005)
- [ ] T002 [US1] Remove the `docs/pdf` entry from the default list in `scripts/experiments/citations.py` (FR-001)
- [ ] T003 [US1] Run the four test groups after the change (SC-001)
- [ ] T004 [US1] Compare old and new reports on planted inputs in a temporary tree: defaults, named folder, no folder; record commands and hashes in `evidence/equivalence.md` (FR-002, FR-003, SC-002)
- [ ] T005 [US1] Confirm that `docs/lab/engineering/rounds/round6/evidence-release/` is unchanged and record it in `evidence/equivalence.md` (FR-004)

## Dependencies

T001 before T002; T003 to T005 after T002.

## Implementation Strategy

Red test first, then the one-line change, then the proof.
