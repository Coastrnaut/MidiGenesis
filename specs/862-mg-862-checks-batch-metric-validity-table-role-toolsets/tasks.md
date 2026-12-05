# Tasks: Checks batch: metric validity table, role toolsets doc and DAW report comparers (MG-862, R6-280)

**Input**: Design documents from `specs/862-mg-862-checks-batch-metric-validity-table-role-toolsets/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/repo-check-subcommands.md

**Tests**: required (test-first). Named tests: governance.r6_metric_validity_table, core.role_toolsets_doc,
governance.daw_reaper_reports, governance.daw_ableton_reports, governance.r6_repo_check_batch_parity. Planted cases run
under the existing governance.r6_repo_check_helpers.

## Phase 1: Setup

- [ ] T001 Configure `cmake --preset windows-msvc` in the slot and save `ctest --preset windows-msvc-release -N` to .autonomy/evidence/MG-862/ctest-names-before.txt
- [ ] T002 Add the independent oracle sources (tests/oracles/fileformat/smf.cpp, sha256.cpp) to mg_repo_check in tools/repo_check/CMakeLists.txt

## Phase 2: Foundational

- [ ] T003 Write the batch-local Python-faithful value header (None/bool/int/float/str/list/tuple/dict, ==, <, min/max keeping the first of equals, repr/str, `.6f`, round(x, n), round(x), json.dumps(indent=2, sort_keys=True, ensure_ascii=True), conversion from mg::Json keeping int/float) in tools/repo_check/checks/r6_280_py.h
- [ ] T004 Write a planted self-test for the header's float repr, round and dumps rules (Python reference strings hard-coded) inside tools/repo_check/checks/daw_reports.cpp self-test (fails before T003 is complete)

## Phase 3: User Story 1 - The four checks run as C++ with the same verdicts (P1)

**Goal**: four subcommands with the Python verdicts. **Independent test**: the four named tests plus governance.r6_repo_check_helpers.

### Tests first (planted cases fail before the implementation they guard)

- [ ] T005 [P] [US1] Planted self-test cases for metric-validity-table (clean, missing table, the seven self-check plants, write output) in tools/repo_check/checks/metric_validity_table.cpp
- [ ] T006 [P] [US1] Planted self-test cases for role-toolsets-doc (clean, stale doc, provider role without rationale, offline role with tools, unknown-role rationale, unreadable table) in tools/repo_check/checks/role_toolsets_doc.cpp
- [ ] T007 [P] [US1] Planted self-test cases for daw-reaper-reports (agree, note count/pitch/CC/tempo changed, sha mismatch, missing report, stale comparison, v1 known finding, newest run v1, no runs) and daw-ableton-reports (pending, agree, note changed, count changed, tempo/signature changed, muted, load error, missing/stale comparison, no runs) on generated MIDI bytes in tools/repo_check/checks/daw_reports.cpp

### Implementation

- [ ] T008 [P] [US1] Implement `metric-validity-table check|write` (card rules, render, first_difference with 160 code points, seven self-checks, same lines) in tools/repo_check/checks/metric_validity_table.cpp
- [ ] T009 [P] [US1] Implement `role-toolsets-doc check|write --table FILE [--doc PATH]` (kind texts and rationale verbatim, same FAIL lines, exit codes) in tools/repo_check/checks/role_toolsets_doc.cpp
- [ ] T010 [US1] Implement `daw-reaper-reports` (expected from the independent SMF reader, compare, states, known findings v1 only, newest run v2, comparison.json) in tools/repo_check/checks/daw_reports.cpp
- [ ] T011 [US1] Implement `daw-ableton-reports` (pending runs, notes rounding, modes, unreadable map, comparison.json) in tools/repo_check/checks/daw_reports.cpp
- [ ] T012 [US1] Write the role tool table driver (execute_process with TIMEOUT 120, failure message naming the program and exit code, then mg_repo_check role-toolsets-doc check --table) in tests/repo_check/drivers/r6-280-role-toolsets.cmake
- [ ] T013 [US1] Build Release, run `mg_repo_check self-test` and each subcommand on the current tree

### Parity and switch (one commit per switch: registration change + Python deletion)

- [ ] T014 [US1] Write the evidence parity driver .autonomy/evidence/MG-862/parity_run.py (current tree + every planted case + write outputs, both verdicts) and run it while the Python files exist; write .autonomy/evidence/MG-862/parity.md and tests/repo_check/parity/r6-280.json
- [ ] T015 [US1] Switch governance.r6_metric_validity_table to mg_add_repo_check in tests/repo_check/batches/r6-280.cmake, remove it from tests/r6_metric_validity.cmake, delete scripts/metric_validity_table.py (same commit)
- [ ] T016 [US1] Switch core.role_toolsets_doc to the batch driver in tests/repo_check/batches/r6-280.cmake (registration appended to MG_REPO_CHECK_REGISTRATIONS), remove it from tests/mcp/CMakeLists.txt, delete scripts/role_toolsets_doc.py (same commit)
- [ ] T017 [US1] Switch governance.daw_reaper_reports and governance.daw_ableton_reports in tests/repo_check/batches/r6-280.cmake, remove them from tests/governance/CMakeLists.txt, delete scripts/daw/reaper_report_compare.py, scripts/daw/ableton_report_compare.py and tests/oracles/smf_reader_independent.py (same commit)

## Phase 4: User Story 2 - Generated files stay byte-identical (P1)

**Independent test**: write modes into scratch paths compared byte for byte (recorded by T014).

- [ ] T018 [US2] Record write-mode byte comparisons (metric table, role doc, every exercised comparison.json) in .autonomy/evidence/MG-862/parity.md (write cases)
- [ ] T019 [US2] Confirm the committed table, role doc and both REAPER comparison.json files are unchanged (`git diff --stat main` lists none of them)

## Phase 5: User Story 3 - The batch is recorded and the old files are gone (P2)

- [ ] T020 [US3] Re-run `cmake --preset windows-msvc`; save `ctest -N` to .autonomy/evidence/MG-862/ctest-names-after.txt and the diff to ctest-names.diff (must be empty)
- [ ] T021 [US3] Record `git ls-files` of the five removed files (empty) in .autonomy/evidence/MG-862/git-ls-files.txt
- [ ] T022 [US3] Update documents naming removed files: docs/guides/daw-compatibility.md, docs/production/midi-production-export.md, scripts/daw/reaper_import_check.lua (comment), tests/core_standalone/role_tool_use_check.cpp (comment)

## Phase 6: Polish and verification

- [ ] T023 Portability and offline scan of the new files (no windows.h, Win32, COM, cmd, powershell; no socket, http or network header or call, FR-011) into .autonomy/evidence/MG-862/portability.txt
- [ ] T024 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_metric_validity_table|core\.role_toolsets_doc|governance\.daw_reaper_reports|governance\.daw_ableton_reports|governance\.r6_repo_check_batch_parity)"` gives Total Tests: 5; run them plus governance.r6_repo_check_helpers; log to .autonomy/evidence/MG-862/named-tests.log
- [ ] T025 Core-release build and tests: skipped (B6, gate covers)
- [ ] T026 Merge main (commit at once), Release build, full Release ctest -j 8 (below-normal); rerun load-related timeouts alone; logs in .autonomy/evidence/MG-862/
- [ ] T027 Evidence summary .autonomy/evidence/MG-862/summary.md (commands, exit codes, log sha256, revision); checklist count 0; final report (P9)

## Dependencies

T001-T002 -> T003-T004 -> US1 (T005-T007 before T008-T011; T012; T013; T014 before T015-T017) -> US2 (T018-T019, uses T014) -> US3 (T020-T022) -> T023-T027.
Parallel: T005/T006/T007 and T008/T009 touch different files.

## Implementation strategy

MVP = US1 (the four checks ported with parity); US2 and US3 are recorded from the same runs.
