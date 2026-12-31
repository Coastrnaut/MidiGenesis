# Tasks: the judge names bars (MG-4577)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/judge-places.md](contracts/judge-places.md)

**Tests**: asked for by the acceptance; each planted fault stands in brackets.

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-low-2-fixed-1231.md, section MG-4577, sha256 77b62974d6, and reads-low-3-fixed-1231.md, part 4, section MG-4577, sha256 70e3f89516, read at 7e9c60c9c7) Confirm on the current commit that no finding names a bar, and list all readers of the judge's result and of stored reasons (src/orchestration/factory_post.cpp, src/orchestration/factory_reprove.cpp, src/gui, scripts/), above all any text sent to an AI; note both in specs/4577-mg-4577-judge-names-bar/research.md
  The note is research.md R6 (both parts). `core.mg4577.not_for_ai` no. 798 Passed in gate 37 (68740bde79).

## Phase 2: Foundational

- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4577_judge_places_check.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5473-5475 Passed) Add the finding place to include/midigenesis/analysis/factory_judge.h with the rules of data-model.md: "at most 6, in song order", "`song_bar`, `last_song_bar` (1 or more, last not below first)", "`places`: all places found, not below the number listed"; add the bar of a tick in src/analysis/factory_judge.cpp

## Phase 3: User Story 1 - I open the song at the bar of a finding (P1)

**Goal**: bars. **Independent test**: one made-up song for each finding.

- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4577_judge_places_check.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5473-5475 Passed) Test `analysis.mg4577.finding_bars` in tests/analysis/mg4577_judge_places_check.cpp: each finding of FR-002 with its fault in known bars, a change of metre, an early note, 7 places, two copied runs, a model that repeats itself (A B A C D B A E in bars 17 to 24 and 41 to 48), a loop of one bar, a copied run of 3 bars beside 10 empty bars, kick and bass 14 and 16 ms apart, a silence before the first note, silences inside a bar and over bar lines (FR-001, FR-002, FR-004, FR-009, FR-010, SC-002) [planted: clock time only; bars from 0; all bars 4/4; share of copied bars only; the shorter run; only the first equal bar is compared; the sides overlap; empty bars count as equal; a pair within 15 ms is named; a silence before the first note has no bars; the bar of the next note is named; the seventh place vanishes]
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4577_judge_places_check.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5473-5475 Passed) Keep the places in the loops of src/analysis/factory_judge.cpp

## Phase 4: User Story 2 - A finding without a bar says so (P1)

**Goal**: no invented bar. **Independent test**: a short song.

- [x] T005 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4577_judge_places_check.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5473-5475 Passed) Test `analysis.mg4577.every_rule_has_a_place` in tests/analysis/mg4577_judge_places_check.cpp: all codes of both profiles, holds, remarks and read-back; whole song, chart lines, no notes, "not measured" and "not applicable" (FR-001, FR-003, FR-007, SC-001) [planted: "too long" gives bar 1; a new rule without a case; a value that wasn't measured says "whole song"]; complete src/analysis/factory_judge.cpp

## Phase 5: User Story 3 - Old results stay valid (P1)

**Goal**: only additions. **Independent test**: kept songs before and after.

- [x] T006 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4577_judge_places_check.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5473-5475 Passed) Test `analysis.mg4577.old_fields_same` in tests/analysis/mg4577_judge_places_check.cpp: today's fields of all kept songs, the hash of the rules, a record without places (FR-005, FR-006, SC-003) [planted: the place in the sentence; a record without places refused]
- [x] T007 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4577_places_in_record_check.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 790-792 Passed) Write the fields in `judgementJson` in src/analysis/factory_judge.cpp and `where` beside the reasons in src/orchestration/factory_post.cpp; test `core.mg4577.record` in tests/core_standalone/mg4577_places_in_record_check.cpp: send an unreadable line and a warning with and without a line through the post step (FR-003, FR-006, FR-012) [planted: an unreadable line has no field `line`; the reason lacks the place; the line isn't found behind the code]

- [x] T010 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4577_places_in_record_check.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 790-792 Passed) Write the mark in src/orchestration/factory_post.cpp and read it in src/orchestration/factory_reprove.cpp; test `core.mg4577.proved_again` in tests/core_standalone/mg4577_places_in_record_check.cpp with a record made before the feature (written by the older program and kept as a small test file, not a new record with fields taken out), one made after it, and an unknown mark (FR-008, SC-004) [planted: always with places]
- [x] T011 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4577_places_in_record_check.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 790-792 Passed) T001 found no route to an AI, so test `core.mg4577.not_for_ai` in tests/core_standalone/mg4577_places_in_record_check.cpp keeps the list of all source files that read the judge's result or a song's record, and turns red for a new one (FR-011) [planted: the text of an AI request reads the record]

## Phase 6: Polish

- [x] T008 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: docs/mgl/chart.md, "Where a finding of the judge is") Describe the places in docs/mgl/chart.md with the approved wording
- [x] T009 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 3954, 3953 and the factory post tests Passed) Run the targeted tests and the part's user-path test through the real binary

## Dependencies

Joins last, after MG-4575 (silence) and MG-4576 (ranges). T001 → T002 → T003, T004 → T005 → T006, T007 → T010, T011 → T009. T008 after the wording is approved.

**Parallel**: T008 beside T006.

## Implementation strategy

Stories 1 and 2 belong together; story 3 is proven in the same commit series before the part joins.
