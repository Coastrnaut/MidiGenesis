# Tasks: a stale-context conflict names its bars to the person (MG-4933)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/clash-line.md, quickstart.md

A box is ticked only from a build or test log that is named beside it. Plants are in `C:/GIT/MidiGenesis-tmp/spec-handover/`.

## Phase 1: User Story 1 - The person knows where to look (P1)

**Independent test**: `caseStaleBars` in tests/orchestration/song_outcome/missing_parts_check.cpp

- [x] T001 [US1] Test `caseStaleBars` in tests/orchestration/song_outcome/missing_parts_check.cpp: a stale conflict from the real merge, its line and data (AC 1, AC 2); joined and separate lines, one bar, a hole, an unknown part (AC 3, edge cases). Plants `planted-mg4933-bars-left-out.patch` and `planted-mg4933-parts-joined.patch` turn it red (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary test `core.full_song_missing_parts` is enough.)
- [x] T002 [US1] `clashWith`, `clashBars` and `missingPartOf` in include/midigenesis/orchestration/full_song_workflow.h and src/orchestration/song_outcome.cpp (FR-001, FR-002)
- [x] T003 [US1] `recordMissingParts` keeps the job report of each range and uses `missingPartOf`, src/orchestration/full_song_workflow.cpp
- [x] T004 [US1] The line and the JSON fields in src/orchestration/song_outcome.cpp (FR-001 to FR-004)

## Phase 2: Polish

- [x] T005 docs/cli/README.md: the line of a stale conflict and the two JSON fields
- [x] T006 The other song outcome tests stay green (FR-004, FR-005); quickstart steps 1 to 3 run
- [x] T007 The owner's word on the line (contracts/clash-line.md) (Decision 494, 2026-12-31, rule 3: a line of a finished song's report is in no risk area; it goes in directly and is listed, closeout/words-u1.md.)

## Dependencies

T002 before T003 and T004; T001 is green after them. One story; T005 can go beside the others.
