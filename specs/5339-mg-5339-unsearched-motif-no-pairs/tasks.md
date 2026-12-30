---
description: "Task list for MG-5339: a motif that was not searched gets its status and no pairs"
---

# Tasks: A motif that was not searched gets its status and no pairs

**Input**: `specs/5339-mg-5339-unsearched-motif-no-pairs/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - No claim of a search that wasn't made (P1, MVP)

**Goal**: no pairs for an unsearched motif. **Independent test**: core.r6_album_motif_map. No setup or foundation is needed.

- [ ] T001 [P] [US1] Links of the two-note and the five-note motif in `tests/r6/autonomy/album_motif/album_motif_map_check.cpp` (FR-001, FR-002); red at the commit of the tests
- [ ] T002 [P] [US1] The same through the command in `tests/cli/studio/album_g146/album_g146_check.cpp` (FR-001, FR-002)
- [ ] T003 [US1] Return no pairs in `src/analysis/album/album_motif_order_links.cpp` (FR-001)

## Phase 2: Polish

- [ ] T004 Name the rule in the comment of `include/midigenesis/analysis/album_motif_order_links.h`
- [ ] T005 Build and run the test selection of `quickstart.md` green

## Dependencies

T001 and T002 first (red, in parallel), then T003 and T004; T005 last.
