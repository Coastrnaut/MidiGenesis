# Tasks: Goldens, re-pin cause and lab binaries drop (MG-859, R6-284)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/commands.md
**Tests**: required (preamble S5). Named tests: governance.r6_update_goldens_report, governance.r6_repin_cause,
governance.lab_bin_drop, governance.r6_repo_check_batch_parity (plus governance.r6_pin_manifest,
governance.r6_mcp_interop_structural, governance.r6_model_ref_single_source, which move with this batch).

## Phase 1: Setup

- [X] T001 Record the before name list `ctest --preset windows-msvc-release -N` (sorted names) to .autonomy/evidence/MG-859/ctest-names-before.txt
- [X] T002 Record the Python originals' verdicts on the current tree and on every planted case (scratch parity runner under out/r6-284-parity/, temporary roots redacted) to out/r6-284-parity/old/*.txt

## Phase 2: Foundational

- [X] T003 Create tools/repo_check/checks/r6_284_util.h: CRLF normalisation, Python splitlines reuse, difflib changed-line count (CPython matching blocks, autojunk=False), sorted and compact JSON dumps on py::Value, key=value plan file read/write, Python list repr, sha256 hex of bytes and files, preferred-separator path text
- [X] T004 Create tests/repo_check/batches/r6-284.cmake (empty registration block) and tests/repo_check/r6-284/ driver folder

## Phase 3: User Story 1 - goldens update and check-pins (P1)

**Independent test**: `ctest -R "^governance\.r6_(update_goldens_report|pin_manifest)$"`

- [X] T005 [US1] Write tests/repo_check/r6-284/update_goldens_driver.cmake (cases of the former test_update_goldens.py: reason missing/empty/blank, unknown class, dirty tree, stale build, report fields, no-op rerun, one added tool = one catalogue line) and register governance.r6_update_goldens_report in tests/repo_check/batches/r6-284.cmake; confirm it fails before T008 (red)
- [X] T006 [US1] Write tests/repo_check/r6-284/pin_manifest_driver.cmake (cases of the former test_pin_manifest.py: real tree passes, paper pins determinism, real library copy in-place change, planted in-place change, unlisted literal, behaviour without property check / unregistered, input count drift, behaviour count change passes, new versions after `--class pins`, regeneration refuses an in-place change) and register governance.r6_pin_manifest; red before T007
- [X] T007 [US1] Implement `goldens check-pins` and `goldens update --step pins` (scan literals, registered tests, check and regenerate the manifest) in tools/repo_check/checks/goldens.cpp
- [X] T008 [US1] Implement `goldens update --step preflight|mcp|report` and `goldens changed-lines` in tools/repo_check/checks/goldens.cpp
- [X] T009 [US1] Write the front end cmake/goldens_update.cmake (git data, preflight, classes in order with TIMEOUT, report, CHECK_PINS mode, exit codes via cmake_language(EXIT))
- [X] T010 [US1] Run both drivers green; record new verdicts in out/r6-284-parity/new/

## Phase 4: User Story 2 - MCP structure and model-reference single source (P1)

**Independent test**: `ctest -R "^governance\.r6_(mcp_interop_structural|model_ref_single_source)$"`

- [X] T011 [US2] Write tests/repo_check/r6-284/mcp_structural_driver.cmake (cases of the former test_mcp_interop_structural.py) and register governance.r6_mcp_interop_structural; red before T012
- [X] T012 [US2] Implement `goldens serve-planted` (planted MCP server: initialize, tools/list, resources/list, ping, -32601; --drop, --break nojsonrpc|both|extra; compact sorted JSON) in tools/repo_check/checks/goldens.cpp
- [X] T013 [US2] Implement `model-ref-single-source` with `--self-test` planted copies in tools/repo_check/checks/model_ref_single_source.cpp; register governance.r6_model_ref_single_source with mg_add_repo_check; red before the body
- [X] T014 [US2] Run both tests green; record verdicts

## Phase 5: User Story 3 - repin cause (P1)

**Independent test**: `ctest -R "^governance\.r6_repin_cause$"`

- [X] T015 [US3] Write tests/repo_check/r6-284/repin_cause_driver.cmake (cases of the former test_repin_cause.py incl. --json merge range and bad range = 2) and register governance.r6_repin_cause; red before T016
- [X] T016 [US3] Implement `repin-cause --dump DIR [--json]` in tools/repo_check/checks/repin_cause.cpp with `--self-test` cases for the classification rules
- [X] T017 [US3] Write the front end cmake/repin_cause.cmake (rev-list, diff-tree, log, show dumps; error.txt on git failure)
- [X] T018 [US3] Run green; record verdicts

## Phase 6: User Story 4 - lab binary drop (P2)

**Independent test**: `ctest -R "^governance\.lab_bin_drop$"`

- [X] T019 [US4] Write tests/repo_check/r6-284/lab_bin_driver.cmake (cases of the former test_lab_bin_drop.py: manifest fields and hashes, docs/lab dirty exclusion, prune keep 3/0, stale/missing refusals and --allow-stale, dry run, rerun replaces, CLI OK line, PE imports of a real exe and a non-PE file) and register governance.lab_bin_drop; red before T020
- [X] T020 [US4] Implement `lab-bin prepare|finish|imports` in tools/repo_check/checks/lab_bin.cpp with `--self-test` cases (porcelain paths, non-PE, capture records)
- [X] T021 [US4] Write the front end cmake/lab_bin_drop.cmake (git data, prepare, windeployqt and captures with TIMEOUT, finish, staging cleanup)
- [X] T022 [US4] Run green; record verdicts

## Phase 7: User Story 5 - parity, deletion and callers (P1)

- [X] T023 [US5] Byte-identical goldens: on a clean committed tree run `cmake -DREASON=... -DCLASS=mcp,pins -P cmake/goldens_update.cmake` and the Python front end; record before/after sha256 of every written golden in .autonomy/evidence/MG-859/parity.md
- [X] T024 [US5] Write tests/repo_check/parity/r6-284.json (all checks, tests, replaces, cases with old/new exit, defect count, digest) and .autonomy/evidence/MG-859/parity.md (full lines)
- [X] T025 [US5] In one commit: delete scripts/update_goldens.py, scripts/repin_cause_check.py, scripts/lab_bin_drop.py, tests/r6/goldens/*.py, tests/r6/goldens/goldens_tests.cmake, tests/scripts/test_lab_bin_drop.py, tests/scripts/mcp_refresh_goldens.py, tests/lab_bin.cmake; remove their include lines in tests/CMakeLists.txt and tests/governance/CMakeLists.txt; update callers docs/guides/build.md, docs/mcp/protocol.md, tests/cmake/mcp_stdio_test.cmake comments, tests/fixtures/pins-manifest.json notes (trailer `Re-pin-cause: MG-859`), tools/repo_check/repo_check.h note
- [X] T026 [US5] Re-configure; record the after name list and the diff to .autonomy/evidence/MG-859/ctest-names-after.txt and ctest-names.diff (empty)

## Phase 8: Polish

- [X] T027 Test-count check `ctest --preset windows-msvc-release -N -R "^(governance\.r6_update_goldens_report|governance\.r6_repin_cause|governance\.lab_bin_drop|governance\.r6_repo_check_batch_parity)"` = 4; run the named tests plus the three moved tests and governance.r6_repo_check_helpers; log to .autonomy/evidence/MG-859/
- [X] T028 Core-release build and tests: skipped (B6, gate covers)
- [X] T029 Merge main, Release build, full Release ctest `-j 8`; rerun load timeouts alone; evidence summary (command, exit code, log sha256, revision) in .autonomy/evidence/MG-859/summary.md; grep evidence for home paths; grep the new C++ and CMake files for windows.h, Win32 calls, cmd and powershell (SC-004, expect none)
- [X] T030 Checklist count 0 (`grep -c "\- \[ \]" specs/859-*/checklists/*.md`); P9 report

## Dependencies

Phase 1 -> 2 -> US1 (T007 before T008/T009) -> US2 (needs goldens.cpp, T012 uses the stdio script) -> US3, US4
(independent of each other) -> US5 -> Polish. Parallel: T015-T017 and T019-T021 touch disjoint files.

## Implementation strategy

MVP = US1 (golden front end); then US2-US4; deletion only after every parity record exists (US5).
