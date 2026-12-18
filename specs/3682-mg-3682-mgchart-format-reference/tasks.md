# Tasks: Normative MGChart format reference (MG-3682)

**Input**: specs/3682-mg-3682-mgchart-format-reference/ (spec.md, plan.md, research.md, data-model.md,
contracts/reference-layout.md, quickstart.md)

**Tests**: The spec requires a test (FR-009..FR-011), so the test tasks are included.

## Phase 1: Setup

- [x] T001 Create docs/mgl/chart.md with the title, the purpose and audience lines, and the section skeleton: Shared syntax, Lanes and drums, Timing, Precedence, Refusals, Directives (one `##` per family: header, pattern, section, take, other)
- [x] T002 [P] Add one pointer line to docs/mgl/chart.md in docs/mgl/README.md

## Phase 2: Foundational (shared sections every entry relies on)

- [x] T003 Write the Shared syntax section of docs/mgl/chart.md. It covers lines and comments (a line starting with `#`; `#`+space, `//` or `;` after whitespace), blank lines, fence lines, END OF SONG, case, words and options `key=value`, numbers (decimal, `a/b`, CHART 3 leading `+`), integers, note names and octaves, chord shapes `++ + t o f m M`, brackets, marks `! ~ / \ '`, repeats `x*N`, `(…)xN`, the at-most-64 rule, `|`, rests `.` and `r`, and places `a-b:s-e` (FR-004)
- [x] T004 Write the Lanes and drums section of docs/mgl/chart.md: both dialects' 26 or 27 lanes with track names, drum lanes, guitars, looseness and spread; KIT and ANVIL; the drum names and pitches, and which lane each drum goes to; the loudness letters of drum rows and note grids per dialect, including the CHART 3 additions (FR-004)
- [x] T005 Write the Timing section of docs/mgl/chart.md. It covers 480 PPQ, 120 ticks per step, bar sizes from METRE including `a/b+c/d`, sections and bar starts, `unit=`, the swing formula and its precedence and exceptions, `late=`, looseness and loudness spread seeded by SEED, the minimum note length of 20 ticks, the same-pitch trim, and the timing rules versions (FR-005)
- [x] T006 Write the Precedence and Refusals sections of docs/mgl/chart.md. Refusals covers severity and delivery (errors hold delivery, warnings and notes do not), skip-and-go-on, what a refused PAT or SECTION line leaves behind, the stopping conditions with their codes, and the MG-3620 check codes (FR-006, FR-007)

## Phase 3: User Story 1 - research derives outcomes from the document alone (P1)

**Goal**: one entry per catalogue id, with the seven fields. **Independent test**: look up `pattern.pump`, `take.order`
and `other.unknown` and predict a fixture's outcome.

- [x] T007 [US1] Write the 10 header entries in docs/mgl/chart.md: header.chart, header.song, header.tempo, header.metre, header.swing, header.seed, header.key, header.part, header.sound, header.layer
- [x] T008 [US1] Write the 23 pattern entries in docs/mgl/chart.md: pattern.pat, pattern.pat_swing, pattern.pat_late, pattern.drum_row, pattern.bar, pattern.clear, pattern.drop, pattern.bars, pattern.pump, pattern.program, pattern.grid, pattern.melody, pattern.stream, pattern.exact, pattern.ring, pattern.bend, pattern.bend_place, pattern.dip, pattern.swell, pattern.cc, pattern.guitar_grid, pattern.anvil, pattern.copy
- [x] T009 [US1] Write the 11 section entries in docs/mgl/chart.md: section.section, section.use, section.use_flag, section.use_options, section.mute, section.derive, section.tempo, section.tempo_ramp, section.metre, section.swing, section.chords
- [x] T010 [US1] Write the 5 take entries and the other.unknown entry in docs/mgl/chart.md: take.take, take.preserve, take.order, take.empty, take.overlap, other.unknown
- [x] T011 [US1] Add the six labelled examples (`chart example <name>`: swing_precedence, take_over_kit, tempo_twice, unknown_outside, unknown_pattern, unknown_section), each with its `Dialect:` line, to the entries they illustrate in docs/mgl/chart.md

## Phase 4: User Story 2 - the reference and the reader stay in step (P1)

**Goal**: a failing test whenever an id is missing, duplicated or unknown. **Independent test**: the three planted
references are refused, each naming its id.

- [x] T012 [US2] Write tests/core/test_chart_reference.cpp (MG_TEST_MAIN_ARGS chart_reference_check). It parses the entries by the layout contract, compares them with mg::chart::nollm::catalogue() ids, and prints `ids 50 agree` or `missing/duplicate/unknown <id>`. It runs the leading-word check with the exempt ids `pattern.drum_row`, `section.use`, `section.use_flag`, `section.use_options`, `section.mute`, `section.derive` and `other.unknown`. It writes three planted copies into the scratch folder and expects each refusal
- [x] T013 [US2] Add the example checks to tests/core/test_chart_reference.cpp. Each example's text must appear exactly in the reference, and each is built with compileChart or checkChart and compared with the stated facts: swing timing, the KICK notes under TAKE, both tempo events and their order, and the three unknown-word codes
- [x] T014 [US2] Register core.chart_reference in tests/core/CMakeLists.txt (mg_test_program mg_core_tests, linking mg_core only, arguments: the docs/mgl/chart.md source path and a build-tree scratch folder, PASS_REGULAR_EXPRESSION `chart_reference_check: OK`)

## Phase 5: User Story 3 - a writer looks up one directive (P2)

- [x] T015 [US3] Check three lines of the funk guide example and the industrial guide example against their entries (`CLEAR 2:5`, `1-4 b over`, `BEND 9 0 > -2 4`). Fix any entry whose effect text does not match the built MIDI, in docs/mgl/chart.md

## Phase 6: Polish

- [ ] T016 Build mg_core_tests and run core.chart_reference, the nollm, chart, factory_prompt and factory_harness suites, then the product guards (tests/ changed). Logs go in MidiGenesis-tmp/f-programme/slot7-*.log
- [x] T017 Record any further guide or FORMAT-v2 differences found while writing in specs/3682-mg-3682-mgchart-format-reference/research.md R4

## Dependencies

T001 → T003..T006 → T007..T011 → T013. T012 needs only T001 plus the layout contract, and it can be written alongside
T007..T010. T014 follows T012. T015 follows T007..T010. T016 is last.

## Parallel examples

- T002 beside T003.
- T012 (test) beside T007..T010 (entries): different files.

## Implementation strategy

The MVP is US1 plus US2 (both P1): the complete reference and the agreement test. US3 is a read-through.
