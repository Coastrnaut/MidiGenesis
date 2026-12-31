# Tasks: Taught chart marks have an effect or a remark (MG-4187)

**Input**: Design documents from `specs/4187-mg-4187-taught-marks-have-an-effect/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/check-findings.md, quickstart.md

**Tests**: requested (each AC has a test on the user's way with its planted fault). Order: tests first (red), KIT over first,
and no build until every test and every fix is written; then one build for everything.

**Organization**: by user story (US1 KIT over, US2 no-effect marks, US3 LAYER, US4 taught-mark comparison).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 After the red rows of T005-T024 are written (their charts exist), record the base MIDI SHA-256 of every test chart with the read-only drop build-proto-1996e5c352 (`midigenesis midi-export FILE --dialect funk|industrial --out X.mid`, scratch folder MidiGenesis-tmp/agent-alias-scratch/marks/), pasted into the byte guard of T004 before the build (analysis O1) (reader tick00, 2026-12-24: tests/fixtures/chart_marks/midi-golden.tsv read by the byte guard; core.chart_marks_bytes Passed in gate 2)

## Phase 2: Foundational

- [X] T002 Create the test program skeleton tests/mgl/chart_marks_check.cpp (modes `remarks`, `bytes`, `taught`, `planted`; helpers: compile a chart text, export MIDI bytes with `writeSmf`, check with `checkChart`, `hasCode`, count findings per code, and assert every new finding's message starts with `line N: ` (FR-009)), linked to mg_core only (reader tick00, 2026-12-24: tests/mgl/chart_marks_check.cpp, tests/mgl/CMakeLists.txt:531-533)
- [X] T003 Register the tests in tests/mgl/CMakeLists.txt: core.chart_marks_remarks, core.chart_marks_bytes, core.chart_marks_taught, core.chart_marks_planted (PASS_REGULAR_EXPRESSION "chart_marks_check <mode>: OK", TIMEOUT 120) (reader tick00, 2026-12-24: tests/mgl/CMakeLists.txt:535-536; all four Passed in gate 2)
- [X] T004 Byte guard (mode `bytes`) in tests/mgl/chart_marks_check.cpp: export every chart of the file and compare with the SHA-256 values of T001; the test states that the MIDI bytes stay (FR-008, SC-002) (reader tick00, 2026-12-24: tests/mgl/chart_marks_check.cpp mode bytes; core.chart_marks_bytes Passed in gate 2)

## Phase 3: User Story 1 - KIT over names the hand drums it removes (P1) MVP

**Goal**: one note per KIT use with `over` that removes notes of own-lane drum patterns placed above it.
**Independent Test**: CONGA then KIT over gives `chart.note.over_kit` with the count; KIT first gives none; KIT over KIT gives none.

- [X] T005 [US1] Red rows in tests/mgl/chart_marks_check.cpp (mode `remarks`): CONGA+PERC then KIT over (note names both patterns, lanes CONGA and PERC, exact counts); KIT first then CONGA (none); KIT over another KIT pattern (none); step-limited `4:13-16 kit over` (count of the notes in those steps only, none when no notes fall there); accepted stays true (reader tick00, 2026-12-24: tests/fixtures/chart_marks/funk.over_kit*.mgchart rows of expected.tsv, detail checks in tests/mgl/chart_marks_check.cpp detailProblem; core.chart_marks_remarks Passed in gate 2)
- [X] T006 [US1] Planted fault in mode `planted`: a count that also counts KIT-pattern notes must fail the exact-count row (reader tick00, 2026-12-24: tests/mgl/chart_marks_check.cpp planted fault 1; core.chart_marks_planted Passed in gate 2)
- [X] T007 [US1] CLI red case in tests/cli/chart_marks.cmake (first line `cmake_minimum_required(VERSION 3.25)`): `midigenesis_ws studio chart check FILE --dialect funk --json` on the CONGA-then-KIT chart lists `chart.note.over_kit` with `"accepted":true`; the swapped chart lists none; register cli.chart_marks_over_kit in tests/cli/CMakeLists.txt (reader tick00, 2026-12-24: tests/cli/chart_marks.cmake, registered as cli.chart_marks at tests/cli/CMakeLists.txt:459; Passed in gate 2)
- [X] T008 [US1] Fix: in src/mgl/chart_expand.cpp `Builder::doSection`, before the `u.over` erase, count the notes to be removed whose source pattern's part is not KIT, grouped by pattern and lane, and `say(u.line, "note: KIT over removes ...")` when above 0 (contract message shape); the erase itself is unchanged (reader tick00, 2026-12-24: src/mgl/chart_expand.cpp:326)
- [X] T009 [US1] Fix: kExpand row `{Prefix, "note: KIT over removes ", "chart.note.over_kit", N}` before the generic `"note: "` row in src/mgl/chart_codes.cpp (reader tick00, 2026-12-24: src/mgl/chart_codes.cpp:120)

## Phase 4: User Story 2 - A mark or option that does nothing is named (P2)

**Goal**: the five warnings of contracts/check-findings.md.
**Independent Test**: each case's chart with the mark warns, without it does not, and both export the same MIDI bytes.

- [X] T010 [P] [US2] Red rows (mode `remarks`) in tests/mgl/chart_marks_check.cpp for `chart.mark.exact_ignored`: `N 1:2:C4!:80` and `N 1:2:C4':80` warn in version 1 and CHART 3; the line without the mark does not; with and without export the same bytes (reader tick00, 2026-12-24: tests/fixtures/chart_marks/funk.exact_marks.fire, funk.exact_marks_v3.fire, funk.exact_marks.clean (as notes per T030); core.chart_marks_remarks and core.chart_marks_bytes Passed in gate 2)
- [x] T011 (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: core.chart_marks_remarks no. 5238 Passed; independent reader: yes, the cases are there as notes, by T030, not as warnings; C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, block 4, kept as reads-nightB4-fixed-1230b.md, sha256 b6de9111fb) [P] [US2] Red rows for `chart.option.len_unused`: `PAT m SYNB len=0.5` with only M lines, `PAT d KIT len=0.5` with only drum rows warn; a pattern with M and G lines does not; a pattern with no note line does not
- [ ] T012 [P] [US2] Red rows for `chart.option.copy_unused`: `PAT b = a vel=-8` and `PAT b = a len=0.5` with no lines warn; a copy with its own M line does not; a copy with only a CLEAR line still warns
- [ ] T013 [P] [US2] Red rows for `chart.swing.compound_metre`: header SWING with METRE 6/8, a section SWING in a 12/8 section, `swing=60` on a PAT in 9/8 warn; 3/4, 5/4, 7/8 do not; `swing=50` does not; an industrial CHART 3 chart in 6/8 with SWING warns, an industrial version-1 chart has no SWING to warn about
- [ ] T014 [P] [US2] Replaced by T030 to T036 (notes, no unplayed controls, own rule ids); not built as written. Red rows for the late `@`: `M @60 C4 1 D4 1` then `M C4 1 @60 D4 1` lists the second line in `chart.velocity.not_carried`; `M r 1 @60 C4 1` (rest before `@`) does not; CHART 3 gives no such warning
- [X] T015 [US2] Planted faults (mode `planted`): each warning made also without its mark fails its "without" row; the late `@` line not listed fails its row (reader tick00, 2026-12-24: tests/mgl/chart_marks_check.cpp planted faults 3 and 4; core.chart_marks_planted Passed in gate 2)
- [ ] T016 [US2] Replaced by T030 to T036 (notes, no unplayed controls, own rule ids); not built as written. CLI red cases in tests/cli/chart_marks.cmake: `studio chart check --json` lists each code on its chart with `"accepted":true`; `midigenesis chart lint` counts the four new warnings as unplayed controls; `midigenesis midi-export` of with and without writes the same bytes; register cli.chart_marks_warnings and cli.chart_marks_lint
- [ ] T017 [US2] Replaced by T030 to T036 (notes, no unplayed controls, own rule ids); not built as written. Fix: the four warnings in src/mgl/chart_diagnose.cpp `readerDiagnostics`, placed before the CHART 3 `continue` (per-line N marks, SWING lines; per-pattern `len=` and copy checks after the walk), with messages as in the contract
- [ ] T018 [US2] Replaced by T030 to T036 (notes, no unplayed controls, own rule ids); not built as written. Fix: in the M-line scan of src/mgl/chart_diagnose.cpp, take a line's own `@` only when it stands before the line's first note; else list the line in `chart.velocity.not_carried` (versions 1 and 2)
- [ ] T019 [US2] Replaced by T030 to T036 (notes, no unplayed controls, own rule ids); not built as written. Fix: add the four warning codes to `unplayedControlCodes()` in src/mgl/chart_diagnose.cpp (FR-012)

## Phase 5: User Story 3 - A LAYER left out of a section is named (P2)

**Goal**: one note per (LAYER, section) where the LAYER is left out.
**Independent Test**: LAYER into SAX with a SAX pattern in the section gives `chart.note.layer_skipped`; without it, none, and the LAYER plays.

- [X] T020 [US3] Red rows (mode `remarks`): LAYER into a lane with a section using a pattern on that lane (note names the LAYER line, section and pattern); the same chart without that pattern (no note; the LAYER's notes are in the MIDI) (reader tick00, 2026-12-24: tests/fixtures/chart_marks/funk.layer_skipped.fire and .clean, detailProblem in tests/mgl/chart_marks_check.cpp; core.chart_marks_remarks Passed in gate 2)
- [X] T021 [US3] Planted fault: a LAYER note also for a played LAYER fails the "without" row (reader tick00, 2026-12-24: tests/mgl/chart_marks_check.cpp planted fault 2; core.chart_marks_planted Passed in gate 2)
- [X] T022 [US3] Fix: in src/mgl/chart_expand.cpp, where a layer job gets `go == false`, `say(l.line, "note: LAYER into <lane> is left out of section <s>: pattern <p> already plays on <lane> there.")` (reader tick00, 2026-12-24: src/mgl/chart_expand.cpp:481, wording widened by T035)
- [X] T023 [US3] Fix: kExpand row `{Prefix, "note: LAYER ", "chart.note.layer_skipped", N}` before the generic `"note: "` row in src/mgl/chart_codes.cpp (reader tick00, 2026-12-24: src/mgl/chart_codes.cpp:121)

## Phase 6: User Story 4 - Each taught mark is compared with and without it (P3)

**Goal**: ledger AC-1.
**Independent Test**: every row of the taught-mark table changes the MIDI or has its remark; the planted check without `chart.mark.short_ignored` fails the G-line `'` row.

- [X] T024 [US4] Taught-mark table (mode `taught`) in tests/mgl/chart_marks_check.cpp: the rows SC-003 lists (marks `!` `'` on M, G, S, N lines, `X'`, `@`, `len=`, `vel=`, `swing=`, `late=`, copies, KIT `over`, LAYER, SWING, `mute`, SOUND; SC-003 says why `\`, `unit=` and the others have no row), funk, no version line; pass rule of data-model.md (reader tick00, 2026-12-24: tests/mgl/chart_marks_check.cpp taughtRows; core.chart_marks_taught Passed in gate 2)
- [X] T025 [US4] Planted fault (mode `planted`): drop `chart.mark.short_ignored` findings before the comparison; the G-line `'` row must fail (reader tick00, 2026-12-24: tests/mgl/chart_marks_check.cpp planted fault 5; core.chart_marks_planted Passed in gate 2)

## Phase 7: Polish and cross-cutting

- [ ] T026 Replaced by T030 to T036 (notes, no unplayed controls, own rule ids); not built as written. Rules versions in include/midigenesis/mgl/chart_check.h: kCheckRules "mgchart-check/7", kCheckRulesV2 "/8", kCheckRulesV3 "/9", with a comment naming MG-4187; move the expectations in tests/mgl/chart_format3_check.cpp and any other test that names the old strings
- [X] T027 Add rows for the new cli.chart_marks_* tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted) if the core filter drops them, and honesty entries in tests/r6/end_user_paths/honesty-reasons.json for the new driver program (reader tick00, 2026-12-24: tests/governance/gate_core_step/core-step-dropped-tests.tsv:950-951, :962-963; tests/r6/end_user_paths/honesty-reasons.json:78-94)
- [X] T028 One build for everything (shared builder or slot as the lead decides), then the targeted tests: `^(core\.chart_|cli\.chart_|mcp\.chart_|core\.r6_mgl_diag_|cli\.midi_export|governance\.(interface_index|r6_test_honesty|cmake_script_policy)$|core\.gate_core_step_dropped_list)` (reader tick00, 2026-12-24: run by gate 2, .autonomy/evidence/MG-1807/20261224T082002Z/test-product.log, 100% passed)
- [X] T029 Converge table: each FR, SC and AC with file:line or test name, in specs/4187-mg-4187-taught-marks-have-an-effect/converge.md; for FR-011 and SC-004 name that no changed code path writes a stored record and that factory_post.cpp keeps writing the version the check ran with (analysis C1) (reader tick00, 2026-12-24: specs/4187-mg-4187-taught-marks-have-an-effect/converge.md rows FR-011, SC-004, FR-013)

## Phase 8: Convergence

Findings against the spec as clarified on 23 December (lead's decisions 1-3); T014, T016, T017, T018, T019 and T026 describe the first
design (warnings, unplayed controls, ids /7 to /9) and are superseded by the tasks below, not rewritten.

- [X] T030 Make the five no-effect remarks notes in src/mgl/chart_diagnose.cpp (`chart.mark.exact_ignored`, `chart.option.len_unused`, `chart.option.copy_unused`, `chart.swing.compound_metre`) and give the late-`@` line its own note `chart.velocity.late_at` naming the last `@` before it, with `chart.velocity.not_carried` byte-for-byte as on main per FR-002..FR-006, FR-008 (contradicts) (reader tick00, 2026-12-24: src/mgl/chart_diagnose.cpp:233-264, :464; core.chart_marks_remarks Passed in gate 2)
- [X] T031 Keep `unplayedControlCodes()` as on main (none of the seven notes in it) and add `isMarksNoteCode()` per FR-012 (contradicts) (reader tick00, 2026-12-24: src/mgl/chart_diagnose.cpp:504-512; core.chart_marks_remarks Passed in gate 2)
- [X] T032 Make the rules versions one table of twelve `{id, chart version, fills drum rows, MG-4187 notes}` in include/midigenesis/mgl/chart_check.h and src/mgl/chart_check.cpp on MG-4253 (round2/factory-2 35f57f9111): checks name /10 to /15, `rulesFillDrumRows()` reads the table, `CheckOptions::marks` off checks as /3 to /9; move the expected ids in tests/cli/chart_filled_row.cmake, tests/core_standalone/factory_filled_row_check.cpp, tests/mcp/chart_cli_parity_check.cpp, tests/mgl/chart_format3_check.cpp and tests/mgl/chart_marks_check.cpp per FR-009, FR-013 (contradicts) (reader tick00, 2026-12-24: include/midigenesis/mgl/chart_check.h:29-45, src/mgl/chart_check.cpp:302-329, eighteen rows with MG-4221 as FR-009 says; core.chart_rules_versions_table, core.chart_format3 Passed in gate 2)
- [X] T033 Re-prove a record by its own version and refuse an unknown id by name in src/orchestration/factory_reprove.cpp (`PostOptions::checkMarks` in factory_post); tests core.chart_rules_versions_table, core.chart_rules_versions_reprove (twelve records, a joined reply held for a cut row not rebuilt as from one reply, an unknown id) and core.chart_rules_versions_planted (the table with /7 to /9 as MG-4187's or /10 to /12 filling a row; records of /10 to /12 named /7 to /9 or /13 to /15) per FR-013, SC-007 (missing) (reader tick00, 2026-12-24: src/orchestration/factory_reprove.cpp:589-594, src/orchestration/factory_post.cpp:597; core.chart_rules_versions_table, _reprove, _planted Passed in gate 2)
- [X] T034 Prove that the notes change no count: mode `counts` of tests/mgl/chart_marks_check.cpp (core.chart_marks_counts: every chart of tests/fixtures, funk and industrial, same acceptance, error and warning counts, unplayed controls and strict exit with and without the notes), planted fault 7 (one note back to a warning), and in tests/cli/chart_marks.cmake the fire chart and its twin print the same `warnings=W` and `--strict-warnings` exit per US2/AC7, SC-006 (missing) (reader tick00, 2026-12-24: tests/mgl/chart_marks_check.cpp mode counts and planted fault 7, tests/cli/chart_marks.cmake:102-105; core.chart_marks_counts, core.chart_marks_planted, cli.chart_marks Passed in gate 2)
- [X] T035 Name the LAYER's line and the use that leaves it out (pattern, line, bars) in the note of src/mgl/chart_expand.cpp and check it in the `remarks` detail of tests/mgl/chart_marks_check.cpp per FR-007, US3/AC1 (partial) (reader tick00, 2026-12-24: src/mgl/chart_expand.cpp:481; detailProblem checks "LAYER into SAX on line 6" and "its use on line 14, bar 1"; core.chart_marks_remarks Passed in gate 2)
- [X] T036 Update tests/fixtures/chart_marks/expected.tsv (severities note, `chart.velocity.late_at@8:note`), the planted faults 3 and 4 and the honesty reason of chart_marks.cmake per SC-005 (partial) (reader tick00, 2026-12-24: tests/fixtures/chart_marks/expected.tsv, tests/r6/end_user_paths/honesty-reasons.json:92-94; core.chart_marks_planted and cli.chart_marks_planted Passed in gate 2)
- [X] T037 Configure, build midigenesis, midigenesis_ws and mg_core_tests through the build token, then run `^(core\.chart_|core\.factory_filled_row|cli\.chart_|mcp\.chart_|governance\.(interface_index|r6_test_honesty))` through the test pool and keep the log per plan: verification (missing) (reader tick00, 2026-12-24: run by gate 2, log .autonomy/evidence/MG-1807/20261224T082002Z/test-product.log, 100% passed)
- [X] T038 Add FR-012, FR-013, SC-006 and SC-007 with their tests to the converge table of T029 per T029 (partial) (reader tick00, 2026-12-24: specs/4187-mg-4187-taught-marks-have-an-effect/converge.md rows FR-012, FR-013, SC-006, SC-007)

## Phase 9: Convergence

- [X] T039 Build mg_core_tests and midigenesis_ws through the build token after the lead's full test run, then run core.chart_rules_versions_corpus, core.chart_rules_versions_corpus_planted, core.chart_rules_versions_table, _reprove, _planted and core.chart_check; the code of 452d20da3d (src/mgl/chart_check.cpp checkCorpusRowRules and checkCorpusRules, src/cli/studio/studio_chart.cpp) is not built yet, and chart_rules_versions_check was fixed twice before its first build (a26d97977b: it reads its mode from argv through MG_TEST_MAIN_ARGS; 4b144beb83: planted prints OK only with no failure) per FR-014, SC-008 (partial) (reader tick00, 2026-12-24: src/mgl/chart_check.cpp:660-668; core.chart_rules_versions_corpus, _corpus_planted, _table, _reprove, _planted and core.chart_check Passed in gate 2)
- [X] T040 Regenerate the command reference (tests/resources/generated/reference/cli/command-catalog.md, cli-reference.md) and the interface index for check-corpus's new `rules_used` output field and `rules` description, with cmake/regen_generated.cmake or by the lead on main as that script's rule says, then run governance.interface_index per FR-014 (missing) (reader tick00, 2026-12-24: tests/resources/generated/reference/cli/command-catalog.md:28527, cli-reference.md:1839; governance.interface_index Passed in gate 2)
- [X] T041 Add FR-014 and SC-008 with their code lines and tests to the converge table of T029 per FR-014, SC-008 (missing) (reader tick00, 2026-12-24: specs/4187-mg-4187-taught-marks-have-an-effect/converge.md rows FR-014, SC-008)
