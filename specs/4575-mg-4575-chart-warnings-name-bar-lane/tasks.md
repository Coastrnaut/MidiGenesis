# Tasks: chart warnings name bar and lane (MG-4575)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/chart-warnings.md](contracts/chart-warnings.md)

**Tests**: asked for by the acceptance; each planted fault stands in brackets.

## Phase 1: Setup

- [ ] T001 Confirm on the current commit what the four charts of the spec print today, and list all readers of the warnings of `chart lint` and `midi-export` in src/ and scripts/; note both in specs/4575-mg-4575-chart-warnings-name-bar-lane/research.md (written 2026-12-31: R9, read at 95c99dd388; open until a reader has compared it)

## Phase 2: Foundational

- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4575_chart_places_check.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 787 Passed) Add the chart place (`lane`, `section`, `section_bar` "1 or more; 0 if not used", `song_bar` "1 or more; 0 if not used", `places`, and the line beside it) and `chartWarnings` in src/mgl/chart_places.cpp, with the three codes there; use what MG-4576 has made if it is in. Add the lines of mutes and bends and the fields for the finds to include/midigenesis/mgl/chart.h and fill the lines in src/mgl/chart_reader.cpp

## Phase 3: User Story 1 - I find the bar of a dead control (P1)

**Goal**: a place for the old warning. **Independent test**: a pattern in two sections.

- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 787 Passed) Test `core.mg4575.control_place` in tests/core_standalone/mg4575_chart_places_check.cpp: two sections, an unused pattern, a second bar, `1-2 a loop` in a section of four bars with a pattern of one bar (2 places), each of the five warnings of unplayed controls; the old text unchanged (FR-001, FR-002) [planted: only the pattern; section bar as song bar; place inside the text; the pass that starts after the use is counted]; a chart with a pickup, a metre change, two empty bars and two sections of one name [planted: every bar counts as 4/4]
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 787 Passed) Fill the place in src/mgl/chart_places.cpp

## Phase 4: User Story 2 - I hear about a bend that falls back (P1)

**Goal**: name the jump. **Independent test**: `BEND 9 0 > -2 4` under a long note.

- [x] T005 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 788 Passed) Test `core.mg4575.bend_falls_back` in tests/core_standalone/mg4575_chart_places_check.cpp: all scenarios of story 2, a chord, 59 and 60 ticks of ringing after the return, a bend whose notes were taken by `over`; the suggestion for a note of 16 and one of 8 steps and for one with a next note before its end, with `late=50` (cut at the pattern's end, in 4/4 and 6/8, and a shorter note that isn't cut), with swing on an off-beat note, with `unit=2`, `unit=4`, and `unit=6` in 6/8, with a first bend that ends on a bar line (`CHART 3` and before), and a note of 20 steps in a pattern of one bar (no bend, but a next step); with `unit=4` the message says step 4 and step 5; each repaired chart is silent, and one with 3.5 too (FR-003, FR-009, SC-005) [planted: a held bend is named; an ending in mid-note isn't; the suggested length is fixed; the written end is used under `late=50`; sixteenths in `unit=2`; 0.3 of a pattern step in `unit=4`; with `unit=4` the message says step 13 and step 17; a suggestion past the pattern's end; no next step without a bend; `BEND 17` at a bar line]
- [x] T006 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 788 Passed) Find it from the ends of bends in src/mgl/chart_expand.cpp

## Phase 5: User Story 3 - I see what a mute takes with it (P1)

**Goal**: name the lanes. **Independent test**: `mute KIT` with PERC.

- [x] T007 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 789 Passed) Test `core.mg4575.mute_more_lanes` in tests/core_standalone/mg4575_chart_places_check.cpp for both dialects, `mute ALL`, named lanes, steps without notes, TAKE, a conga in the KIT pattern and one in its own, a chord of three (FR-004) [planted: a chord counts as one; the 8 notes aren't mentioned; named lanes warn; the conga of the KIT pattern is named]
- [x] T008 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 789 Passed) Count per lane in the mute loop of src/mgl/chart_expand.cpp

## Phase 6: User Story 4 - I see a long silence before I render (P2)

**Goal**: the judge's rule, earlier. **Independent test**: notes in bars 1 and 4.

- [x] T009 [US4] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: src/analysis/song_silence.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 5472 Passed) Test `core.mg4575.silence_as_judge` in tests/analysis/ beside factory_judge_check.cpp: 2 seconds and one tick more, 4 seconds planned and not, a ringing note, a first note after 2 seconds, tempo change, a silence inside one bar, one over two bar lines, one that touches a bar for 12 and for 13 ticks; judge and check agree on all charts of this feature (FR-005, SC-003) [planted: measured from starts; another limit; the bar of the next note is named too; a silence before the first note is passed over]; a chart with a pickup, a metre change, two empty bars and two sections of one name [planted: every bar counts as 4/4]
- [x] T010 [US4] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: src/analysis/song_silence.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 5472 Passed) Move the rule to src/analysis/song_silence.cpp and call it from src/analysis/factory_judge.cpp and the two commands; the judge's results stay

## Phase 7: Polish

- [x] T011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 3954 Passed) Print the findings in src/cli/chart_identity_cli.cpp and src/cli/main.cpp with the approved wording and the JSON of the contract; test `cli.mg4575.lint_and_export_agree` in tests/cli/: same findings in both, exit codes, `--strict-warnings`, count, bytes of the songs (FR-006, FR-007, FR-008, SC-001, SC-002, SC-004) and the first line of the error output of a refused export is the refusal (FR-011) [planted: export lacks the mute; a new warning makes strict mode refuse; the new warnings stand before the refusal; the suggested bend is written]
- [ ] T014 Test beside the factory post tests in tests/core/ that the check and the record of a song with all three new warnings are the same as before, and that an older record is proved again without a difference (FR-010) [planted: the mute warning is in the check; it is in the record]
- [x] T012 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: docs/mgl/chart.md:381-402) Describe the four warnings in docs/mgl/chart.md
- [x] T013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 3954 Passed) Run the targeted tests and the part's user-path test through the real binary

## Dependencies

T001 → T002 → stories → T011 → T014 → T013. The stories share a test file, so they are done in turn. T012 after the wording is approved.

**Parallel**: T009 and T010 beside story 1; T012 beside T011.

## Implementation strategy

Story 1 alone meets the ledger for the warning of today. Each further story adds one warning.
