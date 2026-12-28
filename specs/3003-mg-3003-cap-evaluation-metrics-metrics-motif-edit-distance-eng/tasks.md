# Tasks: MG-3003 An intro figure is no longer taken for the theme

**Input**: spec.md, plan.md, data-model.md, contracts/motif-reference.md, research.md
**Tests**: requested by the ledger (planted run must be rejected).

**Feature CTest regex**: `^(analysis\.motif_reference_(reference|theme|planted)|core\.metrics_identity_w1|cli\.analyze_motif_reference)$`

**Planted faults (each must be rejected by `analysis.motif_reference_planted`)**:
- PF-1 the theme reported at bar 1 (the intro figure) for the planted song with a 4-bar leading intro (true: bar 5).
- PF-2 `meanDistance` 0 written for a song whose melody line ends inside the intro (true: theme unknown, "no full cell after the intro", `meanDistance` null).

The test builds the correct report, applies each fault to a copy of its JSON, and requires the checker in the test (which recomputes theme bar and unknown state from the planted song) to reject both and accept the unchanged report.

## Phase 1: Setup

- [x] T001 (build-2.log rc 0) Create `include/midigenesis/analysis/motif_reference.h` with `MotifReference` (fields as data-model.md: "when the theme is unknown, `meanDistance` is none (never 0) and `exactRepeats` is 0"), `MotifReference motifReference(const Composition&)`, `Json motifReferenceToJson(const MotifReference&)`; no Qt, no I/O

## Phase 2: Foundational

- [x] T002 (test-a2.log: analysis.motif_reference_* passed) In new `src/analysis/motif_reference.cpp`: melody notes from `melodyNotes(c)` and track names from `melodySource(c).tracks` (`include/midigenesis/analysis/analysis.h:73-74`); intervals between consecutive notes; a local `levenshtein` with unit costs (same as `src/analysis/metric_development.cpp:38-49`, which stays unedited); full cells only
- [x] T003 (test-a2.log: analysis.motif_reference_theme passed) Leading intros in `src/analysis/motif_reference.cpp`: walk `c.sections` in stored order while a section's `type` equals "intro" or its `label` starts with "intro" (both case-insensitive); intro end tick = `timeMap.barToTick(startBar + bars)` of the last of them
- [x] T004 (test-a2.log, three tests registered: reference, theme, planted) [P] Register `motif_reference_check` in `tests/analysis/CMakeLists.txt` (pattern lines 3-10) with entries `analysis.motif_reference_intro`, `analysis.motif_reference_plain`, `analysis.motif_reference_planted`, `PASS_REGULAR_EXPRESSION "motif_reference_check <case>: OK"`, `TIMEOUT 300`
- [x] T005 (test-final3.log: governance.r6_test_honesty passed with entry g15-motif-reference-mg3003, a name pattern, since mg_core_tests already has the test-runners entry) [P] Add a reviewed entry for program `motif_reference_check` (id MG-3003, reason "planted melodies with known cells; OK only after every check") to `tests/r6/end_user_paths/honesty-reasons.json`

## Phase 3: User Story 1 - the reference is in the intro (P1)

**Independent test**: `analysis.motif_reference_reference`

- [x] T006 (test-a2.log: analysis.motif_reference_reference passed; the intro case is named `reference`) [US1] In `tests/analysis/motif_reference_check.cpp` case `intro`: sections intro (bars 1-4, type "intro", a 6-note figure) and verse (bars 5-8, the four-note theme four times from the same pitch plus a closing note on it: 17 notes) → `reference.bar` 1, `inIntro` true, `introEndBar` 5; case `plain`: the same verse alone with one section of type "verse" → `theme.isReference` true, `introEndBar` null
- [x] T007 (test-a2.log: analysis.motif_reference_reference passed) [US1] Reference cell in `src/analysis/motif_reference.cpp`: bar = `tickToBar(first note).bar + 1`; `inIntro` = first note start < intro end tick; "no full cell" when fewer than 4 intervals

## Phase 4: User Story 2 - the theme after the intro (P1)

**Independent test**: `analysis.motif_reference_theme`

- [x] T008 (test-a2.log: analysis.motif_reference_theme passed; the theme checks are in case `theme`) [US2] In case `intro` of `tests/analysis/motif_reference_check.cpp`: `theme.bar` 5, `laterCells` 3, `meanDistance` 0, `exactRepeats` 3; the registry value of `development.motif_edit_distance` (from `registryReport(c).values`, as `analyze --all` prints it, src/cli/main.cpp:1010) equals the mean Levenshtein distance of cells 1..m to cell 0 computed in the test, and the JSON `note` names the development metrics; edge cases: "intro" then "Intro 2" → theme after both; an intro after a verse is not skipped; no sections → theme = reference; line ending in the intro → theme unknown "no full cell after the intro", `meanDistance` null; a line of 3 notes → reference and theme unknown, reason "no full cell"
- [x] T009 (test-a2.log: analysis.motif_reference_theme passed) [US2] Theme in `src/analysis/motif_reference.cpp`: with a leading intro and `inIntro`, cut cells from the first melody note whose start is >= intro end tick; theme = first cell, later cells = following full cells; mean distance over later cells (none when 0 later cells), exact repeats = later cells with equal intervals; without a leading intro, theme = reference cell and its later cells

## Phase 5: Output and planted rejection

- [x] T010 (test-a4.log: cli.analyze_motifReference passed, now registered as cli.analyze_motif_reference) `motifReferenceToJson` in `src/analysis/motif_reference.cpp` per contracts/motif-reference.md (bars 1-based, `meanDistance` 4 decimals, nulls with reasons, the fixed `note` sentence)
- [x] T011 (test-a4.log: cli.analyze_motifReference passed) In `src/cli/main.cpp` cmdAnalyze (line 956), beside the `playing` part: `if (!all) out["motifReference"] = analysis::motifReferenceToJson(analysis::motifReference(c.value()));`
- [x] T012 (test-a2.log: analysis.motif_reference_planted passed) Case `planted` in `tests/analysis/motif_reference_check.cpp`: PF-1 and PF-2 rejected (2 of 2), the unchanged report accepted
- [x] T013 (test-a4.log: passed under the earlier name cli.analyze_motifReference; renamed to the task's name) [P] `cli.analyze_motif_reference` in `tests/cli/CMakeLists.txt`: `midigenesis analyze "${MG_CLI_OUT}/ref.mgproj"`, FIXTURES_REQUIRED cli_song, PASS_REGULAR_EXPRESSION `"motifReference"`

## Phase 6: Polish

- [x] T014 (build-2.log; test-a2.log, test-a4.log, test-a5.log) Build `mg_core_tests midigenesis` through the build token; run the feature regex plus `^cli\.analyze` and `^governance\.(interface_index|r6_test_honesty)$`; `core.metrics_identity_w1` must pass unchanged
- [x] T015 (group-logs/g15/metric-files-unchanged.log: empty diff) `git diff --stat main -- src/analysis/metric_development.cpp resources/analysis docs/metrics` is empty

## Dependencies

T001 → T002, T003 → T006/T007 → T008/T009 → T010 → T011 → T012, T013 → T014, T015. T004, T005 beside T002.

## Implementation strategy

MVP = US1 + T010-T011; then US2 and the planted case. About 2 hours. Shares `src/cli/main.cpp` cmdAnalyze and `tests/analysis/CMakeLists.txt`/`tests/cli/CMakeLists.txt` with MG-3000 (additive, adjacent lines). Not planned (needs research or owner ruling): a `@2` development metric that skips the intro.

## Convergence (outside read, gate 6, 2026-12-25)

- [x] T016 (t1.log: analysis.motif_reference_planted passed) PF-2 uses a melody that ends inside the intro and a written `meanDistance` of 0; the checker in `analysis.motif_reference_planted` decides by the intro's end
- [x] T017 (t1.log: analysis.motif_reference_theme passed) The label rule of FR-002 ("INTRO riff" with type verse) and Intro followed by Intro 2 tested in `analysis.motif_reference_theme`
- [x] T018 (t1.log: analysis.motif_reference_theme and cli.analyze_motif_reference passed) A `meanDistance` of 0.3333 (rounded) tested in `analysis.motif_reference_theme`; `--melody-track` leaves the report unchanged (FR-011) in `cli.analyze_motif_reference`
- [x] T019 (t1.log: the regex ran analysis.motif_reference_reference, _theme and _planted) The feature regex of this file and quickstart.md names the registered tests (`reference`, `theme`, `planted`)
