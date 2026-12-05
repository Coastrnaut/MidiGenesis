# Tasks: Checks batch: UX inventory and capability (MG-844, R6-268)

**Input**: Design documents from `specs/844-mg-844-checks-batch-ux-inventory-and-capability/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

**Tests**: required (preamble S5). Named tests: `ux.inventory_drift`, `ux.capability_map`, `governance.ia_catalogue`,
`governance.r6_repo_check_batch_parity`; negative tests `ux.inventory_negative`, `ux.capability_map_negative`,
`governance.ia_catalogue_negative` keep their names. Test-first here means: the planted self-test cases (ported from
the Python harnesses, failing until each check's rules exist) are written in the same file before the rules, and every
case is shown to fail on its planted defect.

## Phase 1: Setup

- [X] T001 Record `ctest --preset windows-msvc-release -N` names before any change in .autonomy/evidence/MG-844/ctest-names-before.txt
- [X] T002 Record the old verdicts on the current tree: run the four Python registrations (ctest -R of the six old tests, -V) into .autonomy/evidence/MG-844/old-ctest.log

## Phase 2: Foundational (blocking)

- [X] T003 Order-preserving JSON value, Python-compatible parser (with Python `json` error messages), `json.dumps(indent, ensure_ascii=False)` writer, Python equality, `repr`/`str` helpers, universal-newline reader and case-insensitive directory listing in tools/repo_check/checks/ux_json.h and tools/repo_check/checks/ux_json.cpp
- [X] T004 Static GUI scan library and the `ux-gui-inventory [--json]` subcommand in tools/repo_check/checks/ux_gui_inventory.h and tools/repo_check/checks/ux_gui_inventory.cpp (helpers, known dynamic sites, families, comment stripping, call arguments)
- [X] T005 Planted cases for ux_json and ux-gui-inventory (writer round trip, parse error messages, unknown naming site, helper without names) in the selfTest of tools/repo_check/checks/ux_gui_inventory.cpp

## Phase 3: User Story 1 + 2 - checks in C++ with planted negatives (P1)

**Goal**: the three checks run as subcommands with unchanged lines; negatives fail on every planted defect.
**Independent test**: `ctest -R "^(ux\.capability_map|governance\.ia_catalogue)(_negative)?$"` and `ux.inventory_negative` pass.

- [X] T006 [P] [US2] Planted cases of tests/scripts/test_ux_capability_check.py (20 cases: baseline plus 19 planted) as the selfTest and `--plant DIR` writer of tools/repo_check/checks/ux_capability.cpp
- [X] T007 [US1] `ux-capability [--map] [--ia]` rules (header, rows, duplicate, field, stale, orphan, reach, alias, inventory cross-check, IA sections) in tools/repo_check/checks/ux_capability.cpp
- [X] T008 [P] [US2] Planted cases of tests/scripts/test_ia_catalogue_check.py (28 mutations, stale Markdown, 3 input defects, valid catalogue) with the line `ia catalogue selftest: all N defects detected` in tools/repo_check/checks/ia_catalogue.cpp
- [X] T009 [US1] `ia-catalogue [--gui-inventory] [--write-md]` (inventory union, tab tables, item rules, reachable, owners, render, stale_md) in tools/repo_check/checks/ia_catalogue.cpp
- [X] T010 [P] [US2] Planted cases of tests/scripts/test_ux_inventory.py (13 unit cases on synthetic live enumerations) plus drift plants (changed/removed entry, stale md, unreadable JSON, unresolved reference, oracle mismatch, Qt minor note, path leak, screenshot hash mismatch) in tools/repo_check/checks/ux_inventory.cpp
- [X] T011 [US1] `ux-inventory build|check|generate|screenshots` (merge, build, gaps, source dialogs, oracle, diff, leaks, render) in tools/repo_check/checks/ux_inventory.cpp
- [X] T012 [US1] cmake -P driver running the studio tool three times offscreen without the API key variable in tests/repo_check/r6-268/ux_inventory_driver.cmake
- [X] T013 Reconfigure and build mg_repo_check; every self-test case passes and each planted case is shown to fail without its rule (red log .autonomy/evidence/MG-844/red-planted.log: every planted fixture run through its subcommand gives the expected exit and defect line, 67/67)

## Phase 4: User Story 3 - parity, switch and deletion (P1)

**Goal**: parity proven, registrations switched under the same names, Python files deleted in the same commit.
**Independent test**: `governance.r6_repo_check_batch_parity` passes; names diff empty.

- [X] T014 [US3] Parity driver .autonomy/evidence/MG-844/parity_run.py (old vs new on current tree and every `--plant` fixture; recorded live files for the UX inventory) writing .autonomy/evidence/MG-844/parity.md and tests/repo_check/parity/r6-268.json
- [X] T015 [US3] Registrations in tests/repo_check/batches/r6-268.cmake; remove the old ones from tests/round3_ux.cmake, tests/governance/CMakeLists.txt and tests/qt/CMakeLists.txt
- [X] T016 [US3] Private copies: `render_md` in scripts/generated_files.py (and tests/r6/process/test_generated_files.py uses it), `parse_map` in scripts/ux_wireframes.py
- [X] T017 [US3] Delete scripts/ux_inventory.py, scripts/ux_gui_inventory.py, scripts/ux_capability_check.py, scripts/ia_catalogue_check.py, tests/scripts/test_ux_inventory.py, tests/scripts/test_ux_capability_check.py, tests/scripts/test_ia_catalogue_check.py in the same commit as T015
- [X] T018 [US3] Reconfigure; record names after in .autonomy/evidence/MG-844/ctest-names-after.txt and the diff in .autonomy/evidence/MG-844/ctest-names.diff (empty)
- [X] T019 [US3] Search references to the deleted scripts; update only engineering-owned, non-generated files that run them (CMake, scripts, docs/guides, docs/lab/engineering); research-owned docs/lab/** and src/ comments stay unchanged and are listed in the P9 report

## Phase 5: Polish and evidence

- [ ] T020 Test-count check `ctest --preset windows-msvc-release -N -R "^(ux\.inventory_drift|ux\.capability_map|governance\.ia_catalogue|governance\.r6_repo_check_batch_parity)"` = Total Tests 4 (strict anchors check per name), log in .autonomy/evidence/MG-844/named-tests.log with the run of the named tests and the three negative tests
- [X] T021 Portability scan (no windows.h, Win32, cmd, powershell in the new files) into .autonomy/evidence/MG-844/portability.log
- [X] T022 Core-release build and tests: skipped (B6, gate covers)
- [ ] T023 Merge main, Release build, full Release ctest (-j 8, below normal) into .autonomy/evidence/MG-844/full-release-ctest.log; rerun load timeouts alone
- [ ] T024 Evidence summary .autonomy/evidence/MG-844/summary.md (commands, exit codes, log sha256, revision); checklist count 0; P9 report

## Dependencies

T003 → T004 → (T006,T007) (T008,T009) (T010,T011,T012) → T013 → T014 → T015+T016+T017 (one commit) → T018 → T019 → T020..T024.

## Parallel opportunities

T006/T008/T010 touch disjoint files; T007/T009/T011 likewise once T003-T004 exist.

## Implementation strategy

MVP: ux-capability (smallest) end to end with parity, then ia-catalogue, then ux-inventory; one switch commit at the end.
