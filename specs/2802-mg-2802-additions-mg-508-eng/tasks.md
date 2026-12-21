# Tasks: Accepted notes name their candidate, and held notes at the edge of a selection

**Input**: Design documents from `specs/2802-mg-2802-additions-mg-508-eng/`

## Phase 1: Setup

- [ ] T001 Register the two tests in tests/cli/studio/reports/reports.cmake

## Phase 2: User Story 1 - Ask where a note came from (P1)

**Goal**: every note of a phrase names its candidate or none. **Independent test**: hand-written table, planted false answers.

- [ ] T002 [US1] Write the origin mode of tests/cli/studio/reports/note_origin_check.cpp (FR-001..FR-005, SC-001, SC-002)
- [ ] T003 [US1] Write include/midigenesis/workspace/note_origin.h and src/workspace/note_origin.cpp (FR-001..FR-004)
- [ ] T004 [US1] Add `--notes` to `song lineage` in src/cli/studio/studio_song_reports.cpp (FR-005)

## Phase 3: User Story 2 - A held note at the edge of the selection (P1)

**Goal**: held notes are named, clashes refused. **Independent test**: previews over both edges with written results.

- [ ] T005 [US2] Write the edge mode of tests/cli/studio/reports/note_origin_check.cpp (FR-006..FR-008, SC-003)
- [ ] T006 [US2] Add the held notes and the `held_note` problem in src/orchestration/selective_acceptance.cpp and its header (FR-006..FR-008)

## Phase 4: Polish

- [ ] T007 Describe `--notes` in docs/cli/README.md and regenerate tests/resources/generated/reference/cli/command-catalog.md and the interface index
- [ ] T008 Run the new and the existing tests (SC-004), record in specs/2802-mg-2802-additions-mg-508-eng/evidence/run.md

## Dependencies

T003 before T004; T006 after T005; T007 and T008 last. The stories do not depend on each other.

## Implementation strategy

Story 1, then story 2.
