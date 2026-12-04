# Tasks: Per-metric validity record (MetricCard data) (MG-646, R6-006)

**Input**: Design documents from `specs/646-mg-646-per-metric-validity-record-metriccard-data/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/metric-card.md, quickstart.md

**Tests**: required (preamble S5, constitution V). Named tests: `core.r6_metric_validity`,
`governance.r6_metric_validity_table`. Existing suites `core.metric_baseline`, `core.metric_catalog_target`,
`core.song_metrics`, `test_metric_registry`, `test_metric_catalog` stay green.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create tests/r6_metric_validity.cmake (registers `core.r6_metric_validity` as mg_core_tests program `r6_metric_validity_check` from tests/core_standalone/r6_metric_validity_check.cpp, PASS_REGULAR_EXPRESSION `r6_metric_validity_check: OK`; and, inside `if(Python3_EXECUTABLE)`, `governance.r6_metric_validity_table` = `python -I scripts/metric_validity_table.py check`, PASS_REGULAR_EXPRESSION `metric validity table: OK`) and include it from tests/CMakeLists.txt before `mg_finalize_test_runners()`

## Phase 2: Foundational (blocking)

- [X] T002 Declare in include/midigenesis/analysis/metric_registry.h: `enum class EvidenceStatus { Checked, LiteratureOnly, Unchecked }`, `evidenceStatusName()` ("checked", "literature-only", "unchecked"), `kMetricInterpretation = "diagnostic, not quality"`, `struct MetricCard { construct; status = Unchecked; reference; failureModes; interpretation; }`, `MetricCard card;` as the last MetricSpec member, and `std::vector<std::string> metricCardProblems(const MetricSpec&)`; add stub definitions in src/analysis/metric_registry.cpp that compile (cards still blank) so the tests below build and fail

## Phase 3: User Story 1 - Every registered metric states its validity status (P1) MVP

**Goal**: 118 complete cards; exactly the five X6 metrics `checked`, all others `unchecked`.
**Independent Test**: `ctest --preset windows-msvc-release -R "^core\.r6_metric_validity$"`.

### Tests (write first, must fail before T005-T007)

- [X] T003 [US1] Write tests/core_standalone/r6_metric_validity_check.cpp: (AS1) every registry metric has `metricCardProblems(s).empty()`, non-empty construct/reference/failureModes and interpretation exactly "diagnostic, not quality"; (AS2/AS3) the `checked` set equals the independent list {melody.phrase_development, melody.leap_recovery, harmony.chord_tone_ratio, melody.stepwise_ratio, melody.motif_recurrence}, each reference containing "docs/lab/paper/experiments.md X6" and the failure modes of melody.leap_recovery and melody.phrase_development naming "MG-287" (edge case), no `literature-only`, all others `unchecked`; `interval.gap_fill`, `melody.interval_entropy`, `rhythm.accent_alignment` `unchecked` with "X6" in failure modes; export: `registryJson()` parses and every metric carries `card.evidence_status`; (AS4/AS5 negative) copies with blank construct, blank reference, blank failure modes, wrong interpretation, `checked` with a reference lacking "docs/lab/paper/", `literature-only` likewise, are each reported by `metricCardProblems` naming the id; `summarizeCatalog` on a registry copy with one blanked card reports a card gap (FR-012); print `r6_metric_validity_check: OK`
- [X] T004 [US1] Build Release (below-normal, -j 8), run `core.r6_metric_validity`, confirm it fails (red); save the log to .autonomy/evidence/MG-646/red-core.log; commit WIP

### Implementation

- [X] T005 [US1] Implement `metricCardProblems` and fill cards in `buildRegistry()` in src/analysis/metric_registry.cpp: default construct "estimates: " + direction, status unchecked, reference "no validity check recorded; registry source: " + source, failure modes "none recorded (no validity check)", interpretation kMetricInterpretation; override table for the five X6 passes (checked, reference "docs/lab/paper/experiments.md X6 (...)", MG-287 disagreement for leap recovery and phrase development) and the three X6 non-passes (unchecked, X6 result in failure modes; deviations.md items 5 and 10)
- [X] T006 [US1] Count card problems as field gaps in `summarizeCatalog()` in src/analysis/metric_catalog.cpp (FR-012)
- [X] T007 [US1] Export the card in `registryJson()` in src/analysis/metric_registry.cpp as `"card": {construct, evidence_status, reference, known_failure_modes, interpretation}`; document the optional `card` object in docs/metrics/metric-schema-v1.json; rebuild and regenerate docs/metrics/metric-registry.json with `mg_core_tests metric_tool write-docs docs/metrics`
- [X] T008 [US1] Build Release; `core.r6_metric_validity`, `core.metric_baseline`, `core.metric_catalog_target`, `core.song_metrics`, `test_metric_registry`, `test_metric_catalog` pass; commit WIP

## Phase 4: User Story 2 - The validity table is generated from the registry (P1)

**Goal**: docs/lab/engineering/rounds/round6/metric-validity.md rendered by `python -I` and guarded.
**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.r6_metric_validity_table$"`.

### Tests (write first)

- [X] T009 [US2] Write scripts/metric_validity_table.py `check` path and negative self-checks first (render function stub): validates every export card (present, non-empty, allowed status, exact interpretation, checked/literature-only cites "docs/lab/paper/"), compares the committed table with a fresh render (CRLF tolerant), and self-checks that (AS2) a removed row, a changed status, a metric added to the export without regenerating and (AS3) a missing card and an uncited `checked` are each detected; exit 0 with `metric validity table: OK (<n> metrics, <c> checked, <l> literature-only, <u> unchecked; <k> self-checks detected)`, exit 1 with one line per defect
- [X] T010 [US2] Re-run `cmake --preset windows-msvc`; run `governance.r6_metric_validity_table` and confirm it fails (no table yet); save .autonomy/evidence/MG-646/red-governance.log; commit WIP

### Implementation

- [X] T011 [US2] Implement `render` and `write` in scripts/metric_validity_table.py: header naming the generator and the source export, interpretation statement, counts per status, table `| # | id | family | construct | evidence status | reference | known failure modes | interpretation |` in registry order, `|`/newlines in cells replaced by `/`, LF endings
- [X] T012 [US2] Generate docs/lab/engineering/rounds/round6/metric-validity.md with `python -I scripts/metric_validity_table.py write`; `governance.r6_metric_validity_table` passes (AS1, count 118); commit WIP

## Phase 5: Polish and final checks

- [X] T013 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_metric_validity|governance\.r6_metric_validity_table)"` reports `Total Tests: 2`
- [X] T014 `git merge main` (resolve and commit at once), Release build, run both named tests (below-normal, -j 8) and the governance/docs suite `-R "^(governance|docs)\."`
- [X] T015 Core-release build and tests: skipped in the slot (lead override B6; the lead's gate builds and tests windows-msvc-core-release)
- [X] T016 Full Release ctest `ctest --preset windows-msvc-release -j 8` (below-normal); rerun load-related timeouts alone; record both counts
- [X] T017 Write evidence under .autonomy/evidence/MG-646/ (commands, exit codes, log sha256, revision) in evidence.md; no credentials or personal paths
- [X] T018 Checklist count: `grep -c "\- \[ \]" specs/646-mg-646-per-metric-validity-record-metriccard-data/checklists/*.md` prints 0 for each file
- [X] T019 Final P9 report to the lead (slot clean, commits, counts, evidence hashes)

## Dependencies

- T001 -> T002 -> US1 (T003-T008) -> US2 (T009-T012; needs the regenerated export from T007) -> Phase 5.
- US2 depends on US1's export; both stories are P1.

## Parallel opportunities

- T003 (C++ test) and T009 (Python checker) touch disjoint files and could be written in parallel; T009 needs T007's export only to pass, not to be written.

## Implementation strategy

MVP = US1 (cards in the registry and the core test). Then US2 (generated table and governance test). Commit WIP after each phase.
