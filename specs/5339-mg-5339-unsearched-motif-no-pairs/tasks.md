---
description: "Task list for MG-5339: a motif that was not searched gets its status and no pairs"
---

# Tasks: A motif that was not searched gets its status and no pairs

**Input**: `specs/5339-mg-5339-unsearched-motif-no-pairs/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - No claim of a search that wasn't made (P1, MVP)

**Goal**: no pairs for an unsearched motif. **Independent test**: core.r6_album_motif_map. No setup or foundation is needed.

- [x] T001 [P] [US1] (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 547 and 4362 Passed) Links of the two-note and the five-note motif in `tests/r6/autonomy/album_motif/album_motif_map_check.cpp` (FR-001, FR-002); red at the commit of the tests (decision 494: judged by the reader's report reads-494-b.md; no red run seen)
- [x] T002 [P] [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.r6_album_motif_map no. 4341 Passed) The same through the command in `tests/cli/studio/album_g146/album_g146_check.cpp` (FR-001, FR-002)
- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.r6_album_motif_map no. 543, cli.r6_album_motif_map no. 4341, core.album_motif_map_exact_sites no. 545 Passed) Return no pairs in `src/analysis/album/album_motif_order_links.cpp` (FR-001)

## Phase 2: Polish

- [x] T004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Name the rule in the comment of `include/midigenesis/analysis/album_motif_order_links.h`
- [x] T005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.r6_album_motif_map no. 543, cli.r6_album_motif_map no. 4341, core.album_motif_map_exact_sites no. 545 Passed) Build and run the test selection of `quickstart.md` green

## Dependencies

T001 and T002 first (red, in parallel), then T003 and T004; T005 last.
