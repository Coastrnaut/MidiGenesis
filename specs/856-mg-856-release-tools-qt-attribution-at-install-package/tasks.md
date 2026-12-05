# Tasks: Release tools in portable C++ (MG-856, R6-281)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required (preamble S5). Each planted case is written as a failing self-test case before the code it guards.
Named tests: governance.qt_attribution, governance.sbom, governance.distribution, governance.r6_install_without_python,
governance.r6_repo_check_batch_parity.

## Phase 1: Setup

- [X] T001 Record `ctest --preset windows-msvc-release -N` names before the change in .autonomy/evidence/MG-856/ctest-names-before.txt
- [X] T002 Create the batch registration file tests/repo_check/batches/r6-281.cmake (header comment only) and re-run `cmake --preset windows-msvc`

## Phase 2: Foundational

- [X] T003 Implement shared helpers in tools/repo_check/checks/release_util.h (fnmatchcase, Windows Path order, html.escape/unescape, SHA-1, file SHA-256, recursive key sort, Python repr of the launch list, UTF-8 decode with replacement) with helper cases in the qt-attribution self-test

## Phase 3: User Story 1 - Install and package without Python (P1)

**Goal**: install writes the attribution page with CMake and the C++ tool only. **Independent test**: governance.r6_install_without_python.

- [X] T004 [US1] Write the planted cases of tests/scripts/test_qt_attribution.py (complete page, determinism, uncovered plugin, uncovered DLL, unknown Qt file, page without license text, removed section, stale docs page, missing page, install rules, guide-named programs) as self-test cases of tools/repo_check/checks/qt_attribution.cpp; they fail before T005
- [X] T005 [US1] Implement `qt-attribution generate` and `check` with the Python tables and messages in tools/repo_check/checks/qt_attribution.cpp, plus `--plant DIR`
- [X] T006 [US1] Write cmake/qt_attribution.cmake (inputs MG_QT_ATTRIBUTION_TOOL, MG_QT_DOCS, MG_QT_PACKAGE, MG_QT_ROOT; OD-3 FATAL_ERROR on failure)
- [X] T007 [US1] Write the golden fixture tests/repo_check/r6-281/ (synthetic Qt docs, mini repository root, package file list) and generate the expected page, SBOM and package report with the Python tools (python -I) before deletion
- [X] T008 [US1] Write tests/repo_check/drivers/r6-281-install-without-python.cmake (PATH = CMake folder and the system folder only; page, SBOM, report byte comparison; install rules contain no Python; launch and ZIP cases with the stand-in) and tests/repo_check/drivers/package_standin.cpp; register governance.r6_install_without_python in tests/repo_check/batches/r6-281.cmake; it fails before T009
- [X] T009 [US1] Switch cmake/MidiGenesisInstall.cmake to install(CODE) including cmake/qt_attribution.cmake with `$<TARGET_FILE:mg_repo_check>`; warning when the tool or docs are missing

## Phase 4: User Story 2 - Release checks keep names, verdicts and wording (P1)

**Goal**: three tests run the C++ subcommands. **Independent test**: each `--self-test`, governance.r6_repo_check_batch_parity.

- [X] T010 [P] [US2] Write the sbom planted cases (mapped tree, SQLite notice, unknown DLL hold, weights/SoundFonts, SPDX fields, repository mode, foreign license text, determinism) in tools/repo_check/checks/sbom.cpp self-test; then implement `sbom` with `--plant`
- [X] T011 [P] [US2] Write the distribution planted cases (live repository, report file, every Register, Notices and Package case of tests/scripts/test_distribution_check.py) in tools/repo_check/checks/distribution.cpp self-test; then implement `distribution` with `--plant`
- [X] T012 [P] [US2] Write the check-package planted cases (required tools incl. midigenesis_ws_mcp and midigenesis_visualhost, attribution coverage, excluded/forbidden files, developer paths, launch results) in tools/repo_check/checks/check_package.cpp self-test; then implement `check-package` with `--launch-plan`, `--launch-results`, `--plant`; the qt-attribution self-test also runs these cases (shared case function), so governance.qt_attribution covers them as before
- [X] T013 [US2] Write .autonomy/evidence/MG-856/parity_run.py; run old and new on the current tree and every planted case; write .autonomy/evidence/MG-856/parity.md and tests/repo_check/parity/r6-281.json
- [X] T014 [US2] Real install tree byte comparison: install the slot's Release build with the old rules (Python) and the new rules (Python removed from PATH) into out/, compare page, SBOM (fixed --created) and package report; log in .autonomy/evidence/MG-856/install-byte-compare.md
- [X] T015 [US2] One commit per tool: register governance.qt_attribution, governance.sbom, governance.distribution in tests/repo_check/batches/r6-281.cmake, remove them from tests/governance/CMakeLists.txt and delete scripts/qt_attribution.py + tests/scripts/test_qt_attribution.py, scripts/sbom.py + tests/scripts/test_sbom.py, scripts/distribution_check.py + tests/scripts/test_distribution_check.py, scripts/check_package.py in the same commit as its switch

## Phase 5: User Story 3 - Gate and release steps call the new tools (P2)

- [X] T016 [US3] Write cmake/check_package.cmake (ZIP list/extract, unsafe path and one-top-folder refusal, clean-PATH launch with cmake -E env and TIMEOUT 120, two-pass report)
- [X] T017 [US3] Switch callers: cmake/gate.cmake steps package-check/zip-check, scripts/run-gates.ps1 and scripts/release_regression.ps1 package lines, scripts/feature_evidence.py and tools/ledger/reports.cpp `package` source, docs naming the old commands

## Phase 6: Polish

- [X] T018 Portability scan of new files (no windows.h, Win32, cmd, powershell) in .autonomy/evidence/MG-856/portability.log
- [X] T019 `ctest -N` names after; diff against before in .autonomy/evidence/MG-856/ctest-names-diff.txt (no lost name; only addition governance.r6_install_without_python)
- [X] T020 Test-count check (5 named tests) and run them in windows-msvc-release; log .autonomy/evidence/MG-856/named-tests.log
- [X] T021 Core-release build and tests: skipped (B6, gate covers)
- [X] T022 Merge main, Release build, full Release ctest (-j 8, below normal); rerun load failures alone; evidence summary .autonomy/evidence/MG-856/summary.md (command, exit code, log sha256, revision; no home paths)
- [X] T023 Checklist count 0 for every file in checklists/; P9 report

## Dependencies

Phase 2 before all. T005 before T006-T009; T007 golden files come from the Python tools; T010-T012 before T008 and T013; T013-T014 before T015; T016 before T008 launch/ZIP cases pass. US3 depends on US2 (check-package).

## Parallel examples

T010, T011 and T012 touch disjoint files (sbom.cpp, distribution.cpp, check_package.cpp).

## Implementation strategy

MVP = US1 (install without Python). Then US2 parity and deletion, then US3 callers.

## Phase 7: Convergence

- [X] T024 Align SC-003 in spec.md with FR-009 (no name lost, the one added name is governance.r6_install_without_python) per SC-003 (contradicts)
