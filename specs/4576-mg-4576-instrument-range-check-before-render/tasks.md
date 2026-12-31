# Tasks: range check before rendering (MG-4576)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/range-check.md](contracts/range-check.md)

**Tests**: asked for by the acceptance; each planted fault stands in brackets.

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-low-3-fixed-1231.md, part 4, section MG-4576, sha256 70e3f89516, read at 7e9c60c9c7; the two corrections it checks were asked for in reads-low-2-fixed-1231.md, section MG-4576, sha256 77b62974d6) Confirm on the current commit that the example chart gives no range message, that neither command has `--keymap` or `--kit`, and that `parseKeymap` accepts a map with `sources.kit_file.sha256`, and look for readers that take the prefix `chart.range.` for an error, and for readers and tests of the output of the two commands (FR-013); note it in specs/4576-mg-4576-instrument-range-check-before-render/research.md
  The note is research.md R6, with the part for main 8bac560fe5 added on 2026-12-31.

## Phase 2: Foundational

- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4576_range_check.cpp:101-360; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5467-5471 Passed) Move the ranges ("both ends belong to it") to src/analysis/lane_ranges.cpp and read them in src/analysis/factory_judge.cpp; the hash of the judge's constants and all judge tests stay (FR-002)
- [x] T011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4576_range_check.cpp:101-360; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5467-5471 Passed) The place of a built note (section, bar, song bar of its written step) in src/mgl/chart_places.cpp; use MG-4575's function if it is there (FR-005, FR-012)

## Phase 3: User Story 1 - I'm told which notes the instrument can't play (P1)

**Goal**: note, bar, lane. **Independent test**: VIBES on E3.

- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4576_range_check.cpp:101-360; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5467-5471 Passed) Test `analysis.mg4576.instrument_range` in tests/analysis/mg4576_range_check.cpp: both ends and the next note for the 19 lanes with limits, FX at 0 and 127, `up=12`, both sides, second section, more than 6 notes and bars, a note that two patterns put at one place, number equal to the judge's (FR-001, FR-002, SC-001, SC-002, SC-003) [planted: only a number; section bar as song bar; the end itself named; one limit differs; the written note judged; the doubled note counts twice]
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4576_range_check.cpp:101-360; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5467-5471 Passed) Write `rangeFindings` in src/analysis/lane_ranges.cpp

## Phase 4: User Story 2 - I'm told which keys my kit doesn't sound (P2)

**Goal**: silent and untested keys. **Independent test**: the made-up map of the contract.

- [x] T005 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4576_range_check.cpp:101-360; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5467-5471 Passed) Test `analysis.mg4576.kit_keys` in tests/analysis/mg4576_range_check.cpp: every row of the contract's examples, among them GTR 80 and 81; shift; a map without `probed`; no map; bad map; the same note out of the instrument range (FR-003, FR-004, FR-008, SC-005) [planted: a key that is left out counts as silent; it is passed over as fine; without `probed` all others are silent; 80 named or 81 not; a missing lane is passed over]
- [x] T012 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4576_range_check.cpp:101-360; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5467-5471 Passed) Test `analysis.mg4576.keymap_lanes` in the same file: a made-up map with all 27 funk lanes as number and other words; codes; exact names; a number twice; no entry; `LANE GTR name="09 ..."` (FR-009, SC-006) [planted: lanes found by words; the chart's `name=` gives the number; the first of two is taken]
- [x] T013 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4576_range_check.cpp:101-360; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5467-5471 Passed) Test `analysis.mg4576.keymap_kit` in the same file: same kit, other kit, no kit file, map without a hash, an industrial map for a funk chart and the reverse (FR-010) [planted: another kit's map is used; an industrial map is used by its numbers; nothing is said when not compared]
- [x] T006 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4576_range_check.cpp:101-360; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5467-5471 Passed) Write `keymapLaneFor` in src/analysis/must_sound.cpp and the three states, the kit's hash and the dialect of the map in src/analysis/lane_ranges.cpp; `laneFor` and `keyState` stay

## Phase 5: User Story 3 - Nothing is said about notes that don't sound (P2)

**Goal**: no false warning, the right bar. **Independent test**: a muted bar; an early note on beat 1.

- [x] T007 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: mg4576_range_check.cpp:101-360; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5467-5471 Passed) Test `analysis.mg4576.sounding_only` in tests/analysis/mg4576_range_check.cpp: mute, `over`, TAKE, bend, layered notes, a layer with `later=16`, drum lanes, industrial; a note on beat 1 of bar 2 with 5 seeds of looseness and with `late=-50` gives bar 2 (FR-004, FR-005) [planted: a muted note is named; the bar of the sounding start; the copy gets the bar of its model]

## Phase 6: Polish

- [x] T008 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: range_before_render.cmake; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 3953 Passed) Add `--keymap` and `--kit`, the lines and the JSON of the contract to src/cli/chart_identity_cli.cpp and src/cli/main.cpp (option table, help, usage check); print after the last refusal. Test `cli.mg4576.range_before_render` in tests/cli/range_before_render.cmake: both commands agree; a clean export prints nothing; the help says what this silence means (FR-014); an unreadable map leaves no song; the fields of the JSON answer; the severity warning; exit codes; `--strict-warnings`; the first line of the error output of a refused export is the refusal; bytes of the song (FR-001, FR-006, FR-007, FR-011, FR-013, SC-004) [planted: severity error; strict mode refuses; warnings before the refusal; the JSON answer lacks the map's hash; the song is written before the map is refused; a clean export prints a line; the help doesn't say what silence means; a note is moved by an octave]
- [x] T014 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: range_before_render.cmake:123-132; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 3953 Passed) Test in the same file that the stored check and post record of a factory song with notes out of range are the same as before (FR-006) [planted: a range warning is counted in the stored check]
- [x] T009 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: docs/mgl/chart.md, "Notes out of range and silent keys", every point of the task) Describe ranges, `--keymap`, `--kit`, the three states, that `chart.range.` holds errors and warnings, that a silent export doesn't mean that every note sounds, and the difference to `studio chart check --lanes` in docs/mgl/chart.md
- [x] T010 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: range_before_render.cmake; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 3953 Passed) Run the targeted tests and the part's user-path test through the real binary

## Dependencies

No other open feature. T001 → T002, T011 → T003, T004 → T005, T012, T013 → T006 → T007 → T008 → T014 → T010. T009 after the wording is approved.
If MG-4575 joins later, it uses the place function and the list from here.

**Parallel**: T009 beside T008.

## Implementation strategy

Story 1 alone meets the ledger. Story 2 finds the notes that Music reported, so both go into one join.
