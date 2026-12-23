# Tasks: The louder of two meeting drum hits stays

**Input**: `specs/4221-mg-4221-louder-of-two-meeting-drum-hits-stays/` (spec.md, plan.md, research.md, data-model.md, contracts/chart-hits.md)

**Tests**: asked for by research's ruling and the lead; they are written first. A box is ticked only from a named log. "Written" is
not "done": code that no build has compiled keeps its box open.

Planted faults are patches in `C:/GIT/MidiGenesis-tmp/spec-handover/planted-4221-*.patch`, never a switch in the source.

## Phase 1: Setup

- [ ] T001 Write seven made-up charts in tests/fixtures/chart_hits/ (loud first, soft first, flam, take, equal, melody, industrial KIT)
- [ ] T002 Write tests/fixtures/chart_hits/midi-golden.tsv with the program before the change: each chart with SEED 1 to 20, MIDI SHA-256 or `refused`

## Phase 2: Foundational

- [ ] T003 Add `HitPlace`, `LouderHitLost`, `ChartDocument::hitsLouder` and the `hitsLine` options in include/midigenesis/mgl/chart.h
- [ ] T004 Fill each built note's place (tick after swing and `late=`, rounded down, at least 0; written loudness; line; written tick) in src/mgl/chart_expand.cpp, on the written grid too, without changing a start, a draw or a loudness

**Checkpoint**: every byte test of today is still green.

## Phase 3: User Story 1 - The louder hit stays when the chart asks for it (P1)

**Goal**: `HITS louder` keeps the louder of two meeting drum hits. **Independent test**: `core.chart_louder_hit_(louder|flam|take|line)`.

- [ ] T005 [US1] Red test `louder` in tests/mgl/chart_louder_hit_check.cpp: loud and soft, both orders, 20 SEEDs, the loud one stays; three equal and unequal `N` hits: the same one stays for every SEED; every other note as without the line (ruling test 1)
- [ ] T006 [US1] Red test `flam` in tests/mgl/chart_louder_hit_check.cpp: `late=20` on one row, both sound (ruling test 2)
- [ ] T007 [US1] Red test `take` in tests/mgl/chart_louder_hit_check.cpp: the soft TAKE note stays exactly for 20 SEEDs, the loud pattern hit is gone (ruling test 3)
- [ ] T008 [US1] Red test `line` in tests/mgl/chart_louder_hit_check.cpp: the line in both dialects and three versions; another word, no word, the line twice, the line in a pattern or section; the reading from before the feature refuses it; the melody chart and the written grid
- [ ] T009 [US1] Read `HITS louder` in src/mgl/chart_reader.cpp ("before the first PAT or SECTION"; "another word MUST be refused with an error that names the known one")
- [ ] T010 [US1] Take the softer meeting hits out at the end of the build in src/mgl/chart_expand.cpp (a TAKE note always stays; "at equal written loudness the hit placed first MUST stay"), before the overlap check of TAKE notes; pass the reading on in src/mgl/chart_smf.cpp
- [ ] T011 [US1] Keep a `HITS louder` line and a CHART line above it when replies are joined in src/ai/factory/factory_join.cpp, with a case in tests/mgl/chart_louder_hit_check.cpp or the joiner's own test

## Phase 4: User Story 2 - Existing charts and records stay as they are (P1)

**Goal**: no byte, count, exit code or record of an existing chart changes. **Independent test**: `core.chart_louder_hit_(bytes|counts)`, `core.chart_rules_versions_*`, `cli.chart_early_note_bytes`.

- [ ] T012 [US2] Red test `bytes` in tests/mgl/chart_louder_hit_check.cpp: the 140 golden rows without the line (ruling test 4, first half)
- [ ] T013 [US2] Red test `counts` in tests/mgl/chart_louder_hit_check.cpp: every chart fixture in both dialects has the same `accepted`, errors and warnings with and without the note, and so the same exit code and `--strict-warnings` result (ruling test 4, second half, on the fixtures)
- [ ] T014 [US2] Red test in tests/core_standalone/chart_rules_versions_check.cpp: 18 versions; a record of each of the 12 older and 6 new ones is proved by its own; a chart with the line refused under `/10` stays refused in the proof; `/22` is unknown
- [ ] T015 [US2] Add `/16` to `/21` to the table and `CheckRulesVersion::hits`, `CheckOptions::hits` in include/midigenesis/mgl/chart_check.h and src/mgl/chart_check.cpp
- [ ] T016 [US2] Prove a record by its own `hits` in src/orchestration/factory_reprove.cpp and src/orchestration/factory_post.cpp (check and reading)
- [ ] T017 [US2] Move the version ids that existing tests expect of a new check: tests/cli/chart_filled_row.cmake, tests/core_standalone/factory_filled_row_check.cpp, tests/mcp/chart_cli_parity_check.cpp, tests/mgl/chart_format3_check.cpp, tests/mgl/chart_marks_check.cpp; after the merge of MG-4187 (reader V): /10 -> /16, /12 -> /18 and /13 -> /19 in tests/cli/chart_check_corpus_rules.cmake, tests/fixtures/chart_rules_corpus/version1.table.tsv and version1.json (with the table's new SHA-256; its size stays 368 bytes) and the corpus cases of tests/core_standalone/chart_rules_versions_check.cpp
- [ ] T018 [US2] Archive comparison (outside the repository, needs a build): `studio chart check-corpus` of the program before and after over the finished songs; `accepted`, errors and warnings equal; keep counts only
- [ ] T028 [US2] `isMarksNoteCode` in src/mgl/chart_diagnose.cpp holds `chart.note.louder_hit_lost`, so `check-corpus` leaves it out of `raw_notes` and `source_notes` of a CHART 1 chart; tests: mode `counts` of tests/mgl/chart_louder_hit_check.cpp (every fixture), a version-1 corpus with meeting hits in tests/cli/chart_check_corpus_rules.cmake; planted-4221-note-in-corpus-counts.patch must fail both

## Phase 5: User Story 3 - The check names where a soft hit replaced a loud one (P2)

**Goal**: one note per pair of lines with every step. **Independent test**: `core.chart_louder_hit_note`, `cli.chart_louder_hit`.

- [ ] T019 [US3] Red test `note` in tests/mgl/chart_louder_hit_check.cpp: for 20 SEEDs the listed steps equal the loud hits missing in the MIDI of the same SEED; lines, drum, section, bar, step and loudness; none with the line; the TAKE wording; more than two hits (ruling test 5)
- [ ] T020 [US3] Red test tests/cli/chart_louder_hit.cmake: `midi-export` prints the same text and exit code as before for a chart with the loss, also with `--strict-warnings`; `studio chart check --json` lists the note and `accepted: true`
- [ ] T021 [US3] `louderHitsLost` beside the writer in src/mgl/chart_smf.cpp, from the writer's own note pass
- [ ] T022 [US3] The note `chart.note.louder_hit_lost` in src/mgl/chart_check.cpp, last in the list
- [ ] T023 [P] [US3] Describe the line, the note and the versions in docs/mgl/chart.md and docs/cli/README.md

## Phase 6: Polish & Cross-Cutting Concerns

- [ ] T024 Register the tests in tests/mgl/CMakeLists.txt and tests/cli/CMakeLists.txt; honesty reason for the CLI script in tests/r6/end_user_paths/honesty-reasons.json
- [ ] T025 Planted faults as patches, each with the test that must fail: today's rule (`louder`), place without `late=` (`flam`), a TAKE that gives way (`take`), the pass without the line (`bytes`), the note as a warning (`counts`), loudness after the spread (`louder`), a note for every meeting (`note`), old versions proved with the new check (`core.chart_rules_versions_reprove`)
- [ ] T026 First build and test run of all of the above, with `core.chart_lossless` (it reads the seven charts of tests/fixtures/chart_hits) and `core.unspecified_order`; name the log
- [ ] T027 Prove that no song sheet, request text or frozen hash changed: `git diff` over resources/ and the frozen records is empty, and the guard tests that hold those hashes are green in the log

## Dependencies & Execution Order

- T001, T002 before the tests; T003, T004 before T009, T010, T021. Story 1 before story 3's "none with the line". Story 2's T015 before T014's proof.
- The tests of a story are written before its code; T026 needs everything.
- Parallel: T023 with anything; the tests of one file are written one after another.

## Implementation Strategy

Story 1 and story 2 belong together (the line without the proof of unchanged charts is not shippable). Story 3 can follow alone.
