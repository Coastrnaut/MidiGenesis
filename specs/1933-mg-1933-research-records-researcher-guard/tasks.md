# Tasks: drift markers present and matching; keys check reads the technical report (MG-1933)

**Input**: Design documents from `specs/1933-mg-1933-research-records-researcher-guard/`
**Prerequisites**: plan.md, spec.md, research.md, contracts/keys-report.md, quickstart.md
**Tests**: requested by the spec (FR-002..FR-004a, FR-007, SC-001..SC-003): CTest `evidence.r8_drift_markers`,
`evidence.r8_sources_report`; existing `evidence.r8_sources_keys` and `evidence.r8_sources_equivalence` unchanged.
**Organization**: by user story; US1 and US2 touch disjoint files.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Confirm the inputs exist and are read only: docs/lab/paper/manuscript.md (has `## 5. Results`, 0 r6 markers) and tests/r6/paper/drift/fixtures/tables/{results-summary,topic,numbers}.md (19 inline numbers, 2 tables)

## Phase 2: Foundational

- [x] T002 Build `mg_evidence` through the build token (`--target mg_evidence`) after re-running `cmake --preset windows-msvc-ninja`

## Phase 3: User Story 1 - matching markers accepted (P1) [AC-1]

**Goal**: the drift check accepts valid markers, fails on a changed marked value, edits nothing.
**Independent test**: `ctest -R "^evidence\.r8_drift_markers$"`.

- [x] T003 [P] [US1] Create tests/evidence/drift_markers/drift_markers_test.cmake: hash the manuscript and every table file, build the planted copy (results section after `## 5. Results`, both fixture tables verbatim, one sentence per numbers.md marker) in WORK only
- [x] T004 [US1] In tests/evidence/drift_markers/drift_markers_test.cmake assert DRF-017 (exit 0, outcome clean, coverage ratio 1, warnings `[]`, 19 numbers and 2 tables)
- [x] T005 [US1] In tests/evidence/drift_markers/drift_markers_test.cmake assert DRF-031 (E-01/estimate 0.123 -> 0.124 drifts) and DRF-032 (topic row E07 0.500 -> 0.501 drifts), each planted edit checked as applied
- [x] T006 [US1] In tests/evidence/drift_markers/drift_markers_test.cmake assert DRF-030 (real manuscript: no marker -> clean, ratio 0, the no-marker warning; markers -> count printed, not judged) and DRF-018 (all hashes unchanged); end with `r8_drift_markers: OK checks=<n>` or FATAL_ERROR
- [x] T007 [US1] Register evidence.r8_drift_markers in tests/evidence/drift_markers/CMakeLists.txt (FAIL_REGULAR_EXPRESSION `FAIL drift_markers:`, label evidence) and include it from tests/evidence/CMakeLists.txt

## Phase 4: User Story 2 - technical report identifiers checked (P1) [AC-2]

**Goal**: identifiers in technical-report.md are checked with the same rules.
**Independent test**: `ctest -R "^evidence\.r8_sources_(report|keys|equivalence)$"`.

- [x] T008 [P] [US2] In tools/evidence/sources.cpp scan technical-report.md with the manuscript's patterns when it exists in the paper folder (a non-file of that name is an input error), add report-only ids as rows with empty `lines`, and add `report_lines` (sorted) only to rows whose id occurs in the report
- [x] T009 [US2] Add CASE report to tests/evidence/sources/sources_check_test.cmake: no `report_lines` without a report; planted copy with 2402.00002 moved to the report (ok, lines `[]`, report_lines `[2]`); unknown 2501.99999 (missing, report_lines `[3]`, keys fail); folder named technical-report.md fails
- [x] T010 [US2] Add `report` to the case list in tests/evidence/sources/CMakeLists.txt (test evidence.r8_sources_report)

## Phase 5: Polish & Cross-Cutting

- [x] T011 Add sorted rows for evidence.r8_drift_markers and evidence.r8_sources_report to tests/governance/gate_core_step/core-step-dropped-tests.tsv (CRLF kept)
- [x] T012 Run the targeted tests through the test token: `^evidence\.r8_(drift_markers|sources_.*)$` and `^governance\.(interface_index|r6_test_honesty|gate_core_step_dropped_list)$`; record results below
- [x] T013 Confirm no research file changed: `git diff --stat main -- docs/lab` shows nothing from this feature

## Dependencies & Execution Order

T001 -> T002 -> (US1: T003 -> T004 -> T005 -> T006 -> T007) and (US2: T008 -> T009 -> T010) -> T011 -> T012 -> T013.
US1 and US2 are independent (disjoint files): T003 and T008 can run in parallel.

## Implementation Strategy

MVP is US1 (AC-1); US2 (AC-2) follows and is independently testable. Both are P1 and needed for the ledger acceptance.

## Evidence (2026-12-21, branch merged with main at f0470e149f)

- Targeted run through the test token, log build/s6-tc-t3.log: 22/22 passed (the feature tests, the MG-2149 and
  MG-3064 tests, evidence.r8_sources_*, governance.interface_index, r6_test_honesty, gate_core_step_dropped_list,
  r8_repo_check_subcommands, cmake_script_policy, r8_stats_oracle_coverage and its self-test).
- speckit-converge on this tasks.md: converged, no findings.
