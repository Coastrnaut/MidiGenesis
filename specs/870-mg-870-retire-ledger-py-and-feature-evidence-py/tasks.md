# Tasks: Retire ledger.py, feature_evidence.py and their Python harnesses (MG-870)

**Input**: design documents in `specs/870-mg-870-retire-ledger-py-and-feature-evidence-py/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

Tests: the feature is about tests; the fixture and parity tasks are part of each story.

## Phase 1: Setup

- [X] T001 Record the base test-name list of the merged base (`ctest --preset windows-msvc-release -N`) in build/mg870/ctest-N-before.txt (slot-local) and the run times of the seven Python harnesses and the `_diff` tests for SC-006
- [X] T002 Merge main into the branch right before recording (no open merge) and note the pinned commit for `LEDGER_REV`

## Phase 2: Foundational (harness)

- [X] T003 Finish tests/ledger_cpp/ledger_cases.cmake: always drop the `info: local evidence not available` line, resolve each fixture as `EXPECTED/<case set folder>/<case>.txt` so one run may mix sets, print `ledger_cases.cmake: all <n> cases match`
- [X] T004 Add `mg_ledger_cases_command()` to cmake/MidiGenesisLedger.cmake (pinned `LEDGER_REV`, fixed clock, scratch dir, case list) replacing `mg_ledger_diff_command()`
- [X] T005 Fix case expectations found in the parity run: tests/ledger_cpp/cases/commands/05-real-mock-refused.cmake (exit code as ledger.py) and tests/ledger_cpp/cases/extend/66-amend-check-manifests.cmake (pinned id map or dropped, reason in parity.md)

## Phase 3: User Story 1 - ledger kept with mg_ledger alone (P1)

**Independent test**: `governance.r6_mg_ledger_commands` and the lead's cycle with no Python.

- [X] T006 [US1] Confirm `current`, `real`, `summary` in tools/ledger/commands.cpp and tools/ledger/main.cpp match contracts/mg-ledger-commands.md (usage text lists all three; usage errors exit 2)
- [X] T007 [US1] Register `governance.r6_mg_ledger_commands` (cases/commands) in tests/ledger_cpp/CMakeLists.txt

## Phase 4: User Story 2 - fixtures catch an output change (P1)

**Independent test**: the `_diff` tests on fixtures; `_negative` perturbation case.

- [X] T008 [US2] Run the differential harness (tests/ledger_cpp/ledger_diff.cmake) with Python and mg_ledger on the pinned commit for validate, record, set, lint, commands and extend; store logs under .autonomy/evidence/MG-870/parity/
- [X] T009 [US2] Record fixtures with `RECORD=ON` for every set into tests/ledger_cpp/expected/<set>/
- [X] T010 [US2] Convert tests/ledger_cpp/reports_diff.cmake to compare page sha256 values with fixtures in tests/ledger_cpp/expected/reports/ (no Python render, no baseline_check.py)
- [X] T011 [US2] Convert tests/ledger_cpp/negative.cmake to mg_ledger-only usage errors plus the PERTURB case on ledger_cases.cmake; remove tests/ledger_cpp/cases/negative/expect-missing.cmake's Python reference
- [X] T012 [US2] Convert tests/ledger_cpp/roundtrip.cmake to a tracked writer-form fixture instead of writer_form.py
- [X] T013 [US2] Re-register `_validate_diff`, `_record_diff`, `_set_diff`, `_lint_diff`, `_negative`, `_roundtrip`, `_evidence_diff` in tests/ledger_cpp/CMakeLists.txt without Python (each TIMEOUT <= 600 s, FR-013)

## Phase 5: User Story 3 - seven legacy names keep running (P1)

**Independent test**: the seven tests pass; `ctest -N` diff shows +1 name, 0 removed.

- [X] T014 [US3] Re-register `governance.ledger_validator`, `ledger_wording`, `round2_audit`, `ledger_extend_negative`, `ledger_extend_round5_negative`, `ledger_extend_round6`, `round6_amend_sequence` on ledger_cases.cmake with the case subsets of plan.md Design 5 (each TIMEOUT <= 600 s); registered in tests/ledger_cpp/CMakeLists.txt beside the other case sets (outside the Python guard of tests/governance/CMakeLists.txt, which keeps a comment per name)
- [X] T015 [US3] Write the coverage map (each test method of the seven harnesses -> case or reason) into specs/870-mg-870-retire-ledger-py-and-feature-evidence-py/parity.md

## Phase 6: User Story 4 - nothing runs or names the deleted scripts (P2)

**Independent test**: guard and self-test; scan of CMake, tests and guarded docs.

- [X] T016 [P] [US4] cmake/gate.cmake: ledger step runs mg_ledger validate; record hint names `mg_ledger record`
- [X] T017 [P] [US4] Printed hints: tools/ledger/round_amend6.cpp, commands.cpp, reports_cli.cpp, validate.cpp, baseline.cpp; tools/repo_check/checks/handoff.cpp and round6_migration.cpp advice texts name mg_ledger (record/manifest texts unchanged; update case EXPECTs that match changed hint text). baseline.cpp keeps naming scripts/baseline_check.py (part B, MG-873) and handoff.cpp's resume commands check historical handoff documents, so both stay
- [X] T018 [P] [US4] tests/governance/CMakeLists.txt `governance.round6_bootstrap` without -DPYTHON; tests/ledger_cpp/round_diff.cmake drops the ledger.py/fixed_now.py side; tests/r6/process/ledger_lint.cmake, generated_files.cmake, spec_frozen.cmake drop ledger.py
- [X] T019 [P] [US4] scripts/round6_bootstrap.py: `dry-run` and `amend-dry-run` exit 2 naming `mg_ledger round bootstrap dry-run` / `mg_ledger round amend dry-run`
- [X] T020 [US4] tools/repo_check/checks/no_python_tooling.cpp: drop the 11 files from the pending list, part B successor shown as MG-873, add ledger.py and feature_evidence.py to deletedScripts(), update self-test README text and pending line; allow MG-873 in the self-test's successor rule
- [X] T021 [US4] scripts/README.md names what is left in scripts/
- [X] T022 [US4] Delete scripts/ledger.py, scripts/feature_evidence.py, tests/ledger_cpp/fixed_now.py, tests/ledger_cpp/writer_form.py, tests/ledger_cpp/ledger_diff.cmake (CMake, removed with its Python side) and the seven tests/scripts/test_*.py harnesses

## Phase 7: Polish

- [X] T023 Write the rest of parity.md (pinned commit, per-set counts, differences and resolutions, run times before/after, log sha256 values, ctest -N diff)
- [X] T024 Release build via the build token (mg_ledger, mg_repo_check, all), named tests of the plan acceptance, governance/docs subset, `governance.r6_tooling_portable` (FR-011), and a scan that no converted CMake passes or starts Python (SC-005)
- [X] T025 Merge main again, full Release ctest via the build token with `--timeout 900`; rerun load failures alone; record results in parity.md

## Dependencies

Setup -> Foundational -> US2 recording (T008-T009) -> US1/US3 registrations -> US4 deletion (T022 last) -> Polish.
T016-T019 are parallel (different files). US1 needs only T003/T004.

## Implementation Strategy

MVP is US1 + US2 (commands and fixtures on the pinned ledger); the deletion (T022) waits until every converted test
passes without Python.
