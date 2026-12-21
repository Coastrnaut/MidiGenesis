# Tasks: Where a phrase came from (MG-3048)

**Input**: Design documents from `/specs/3048-mg-3048-cap-provenance-audit-revision-provenance-record-eng/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: named in the specification, one per acceptance criterion or more.
**Organization**: by user story.

## Phase 1: Setup

- [X] T001 Register the tests of the group in tests/cli/studio/reports/reports.cmake and include it from tests/CMakeLists.txt (shared by MG-2992, 3038, 3039, 3048, 3050)

## Phase 2: Foundational

- [X] T002 Add include/midigenesis/workspace/phrase_lineage.h and src/workspace/phrase_lineage.cpp: `phraseLineage` walks every parent, keeps the versions whose phrase differs from all parents, counts against the first parent and adds the declared references (FR-001..FR-003, FR-005, FR-007, FR-009)

## Phase 3: User Story 1 - Ask where a phrase came from

**Goal**: steps and references of the selected phrase
**Independent Test**: backlog.mg_3048.ac01_phrase_lineage

- [X] T003 [US1] Add `studio song lineage --track --bars [--revision]` (schema `mg.studio.phrase_lineage/1`) in src/cli/studio/studio_song_reports.cpp (FR-001..FR-003)
- [X] T004 [US1] Write the test in tests/cli/studio/reports/song_lineage_check.cpp: edits, a merge, references, none declared, an empty phrase, a wrong request

## Phase 4: User Story 2 - Pass the record on and keep the history

**Goal**: the record travels with the export and closes
**Independent Test**: backlog.mg_3048.ac01_lineage_in_export, backlog.mg_3048.ac02_history_closed

- [X] T005 [US2] Add `--phrase TRACK:FROM-TO` to `studio export` in src/cli/studio/studio_album_export.cpp: `song.phrase_lineage.json` beside mid, musicxml and package, listed in the manifest (FR-004, FR-008)
- [X] T006 [US2] Write the export test in tests/cli/studio/reports/song_lineage_check.cpp: same bytes twice, exports without the option unchanged, other formats refused
- [X] T007 [US2] Write the history test in tests/cli/studio/reports/song_lineage_check.cpp: undo, redo, restore, a renumbered track, an unreadable version named as an open end

## Phase 5: User Story 3 - Trust the record

**Goal**: a false record is never shown or written
**Independent Test**: backlog.mg_3048.ac02_false_lineage_refused

- [X] T008 [US3] Add `verifyPhraseLineage` in src/workspace/phrase_lineage.cpp and refuse a false record with `studio.report.false`; the export writes nothing (FR-006)
- [X] T009 [US3] Write the test with every planted fault in tests/cli/studio/reports/song_lineage_check.cpp

## Phase 6: Polish

- [X] T010 Regenerate the interface index, the command catalogue and reference, the parity report, scripts/experiments/studio.py and the dropped-test rows (tests/governance/gate_core_step/core-step-dropped-tests.tsv)
- [X] T011 Put the old behaviour back, show that the tests fail, restore it and record the result in quickstart.md

## Dependencies and order

Phase 1 and 2 first, then the stories in order; polish last. Story 2 needs story 1.

## Implementation strategy

The first story alone is usable (minimum version). Each later story adds to it without changing it.
