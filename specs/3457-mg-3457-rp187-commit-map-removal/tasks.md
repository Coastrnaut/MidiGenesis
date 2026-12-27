# Tasks: Delete the RP-187 commit map

**Input**: Design documents from `specs/3457-mg-3457-rp187-commit-map-removal/`

**Prerequisites**: plan.md, spec.md, research.md

**Tests**: named per task; no build and no CTest run by this agent.

## Phase 1: User Story 1 - No leftover map, no reader that needs it (P1)

- [x] T001 [US1] Search tracked files and main's history for a map file by name and by content (FR-001)
- [x] T002 [US1] Search `src/`, `tools/`, `tests/`, `cmake/` and `scripts/` for a reader (FR-001)
- [x] T003 [US1] Read every mention in tracked pages and sort it by kind (FR-003)
- [x] T004 [US1] Delete a tracked map if T001 found one, otherwise state that none exists (FR-002, FR-004)
- [x] T005 [US1] Write the searches, counts and result to `evidence/search.md` (SC-001, SC-002)

## Dependencies

T001 to T003 in any order, then T004, T005.

## Implementation Strategy

Proof first; delete only what the proof finds.

## Phase 2: Convergence

- [X] T006 Decide whether a gate guard for "no commit-map file and no reader" is wanted, or record that the one-time search proof is the accepted evidence, per SC-001 and SC-002 (partial) (lead decision 2026-12-25, reversible: no gate guard; the one-time search proof in evidence/search.md is the accepted evidence, and an outside reader repeated the word searches, not the file-name search, at 76397bbd15 on 2026-12-25 and found one harmless hit, the generated backlog title row of this feature)

## Gate 4c review (2026-12-25)

- T006: the decision it asks for was made later the same day by the lead (see T006).
