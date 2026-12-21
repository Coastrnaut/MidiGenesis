# Tasks: drift markers and technical-report keys (MG-1933)

**Input**: spec.md, plan.md, contracts/keys-report.md

## Phase 1: Setup

- [x] T001 Keep RESUME.md in specs/1933-mg-1933-research-records-researcher-guard/ while work is open; delete it in the last commit

## Phase 2: User Story 1 - matching markers accepted (P1)

- [x] T002 [US1] Write tests/evidence/drift_markers/drift_markers_test.cmake: planted copy of docs/lab/paper/manuscript.md with the fixture tables' markers, assertions DRF-017, DRF-018, DRF-030, DRF-031, DRF-032
- [x] T003 [US1] Register evidence.r8_drift_markers in tests/evidence/drift_markers/CMakeLists.txt and include it from tests/evidence/CMakeLists.txt

## Phase 3: User Story 2 - technical report keys (P1)

- [x] T004 [US2] Read optional technical-report.md and add report_lines in tools/evidence/sources.cpp (output unchanged without the report)
- [x] T005 [US2] Add CASE report to tests/evidence/sources/sources_check_test.cmake and `report` to the case list in tests/evidence/sources/CMakeLists.txt

## Phase 4: Polish

- [x] T006 Add core-step rows for evidence.r8_drift_markers and evidence.r8_sources_report in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [x] T007 Build mg_evidence; run `^evidence\.r8_(drift_markers|sources_.*)$` and `^governance\.(interface_index|r6_test_honesty|gate_core_step_dropped_list)$`; record results below

## Dependencies

T002 -> T003; T004 -> T005; T003, T005 -> T006 -> T007. US1 and US2 are independent.

## Evidence (2026-12-21, after `git merge main` at f0470e149f)

- Log build/s6-tc-t1.log: evidence.r8_drift_markers (18 checks), evidence.r8_sources_report, and the unchanged
  evidence.r8_sources_keys, _equivalence, _recount, _claims, _privacy, _dispositions, _no_network all passed.
- Planted faults caught: changed marked number (DRF-031), changed table cell (DRF-032), unknown report arXiv id
  (missing, keys fail), folder named technical-report.md (input error). Real manuscript: 0 markers, no-marker warning.
