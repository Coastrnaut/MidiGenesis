# Tasks: mg_ledger evidence, owner-review, baseline and CI evidence (MG-839, R6-263)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required (test-first). Named tests: governance.owner_review, governance.baseline_integrity,
governance.baseline_report, governance.ci_evidence, governance.r6_ledger_cpp_evidence_diff (plus the folded
governance.baseline_negative).

## Phase 1: Setup

- [X] T001 Record the CTest name list before any change: `ctest --preset windows-msvc-release -N` into .autonomy/evidence/MG-839/ctest-names-before.txt (after `cmake --preset windows-msvc` in the slot)

## Phase 2: Foundational

- [X] T002 Add Python `json.dumps` variants (sort_keys, ensure_ascii=False, compact separators; indent 2 with sort_keys) in tools/ledger/pyjson.h and tools/ledger/pyjson.cpp
- [X] T003 Add the command dispatch hook (`dispatchReportCommand`) in tools/ledger/reports_cli.h, tools/ledger/reports_cli.cpp, one call in tools/ledger/main.cpp and the new sources in tools/ledger/CMakeLists.txt (commands answer "not implemented" exit 1 until their phase)

## Phase 3: User Story 1 - evidence index and owner review (P1)

**Goal**: pages byte-identical to Python. **Independent test**: governance.r6_ledger_cpp_evidence_diff, governance.owner_review.

- [X] T004 [US1] Write the differential driver tests/ledger_cpp/reports_diff.cmake (real ledger + cases; Python in-process reference via `python -I -c`; mg_ledger `evidence --out`, `owner-review --write --out`, `baseline report --root`; SHA-256 compare; check-mode compare incl. a one-byte edited owner page; Markdown report)
- [X] T005 [P] [US1] Write planted variant cases tests/ledger_cpp/cases/reports/01-*.cmake .. (blocked/failed with and without blocker, sub-gates pending/blocked with object and string evidence, missing evidence file, pipes, long notes, divergence, case-only decision match, R6 proposal notes, checks without tests and with prefix patterns, missing spec path, non-ASCII, no round4 block)
- [X] T006 [US1] Register governance.r6_ledger_cpp_evidence_diff in a separate MG-839 block of tests/ledger_cpp/CMakeLists.txt; configure; run it and see it fail (commands not implemented)
- [X] T007 [US1] Implement renderFeatureEvidence and renderOwnerReview in tools/ledger/reports.h and tools/ledger/reports.cpp
- [X] T008 [US1] Implement `evidence [--check|--stdout] [--out FILE]` and `owner-review [--write|--check] [--out FILE]` in tools/ledger/reports_cli.cpp
- [X] T009 [US1] Switch governance.owner_review to `mg_ledger owner-review --check` (moved from tests/governance/CMakeLists.txt to tests/ledger_cpp/CMakeLists.txt, same name, PASS_REGULAR_EXPRESSION `owner review up to date`)

## Phase 4: User Story 2 - baseline integrity and report (P1)

**Goal**: same verdicts and byte-identical report. **Independent test**: governance.baseline_integrity, governance.baseline_report, governance.baseline_negative.

- [X] T010 [US2] Write tests/ledger_cpp/baseline_negative.cmake (scratch evidence root via `baseline evidence-paths`; 13 cases: clean, changed state, changed check, removed record, inserted duplicate, altered byte, truncated, deleted, digest snapshot, tampered digest value, report then check-stale, stale report, freeze refuses overwrite; parity mode `-DPARITY=ON` runs baseline_check.py too and writes a verdict table)
- [X] T011 [US2] Register governance.baseline_negative (driver), governance.baseline_integrity (`mg_ledger baseline check`) and governance.baseline_report (`mg_ledger baseline report --check-stale`) in tests/ledger_cpp/CMakeLists.txt, removing the old lines from tests/governance/CMakeLists.txt; see them fail before T012
- [X] T012 [US2] Implement `baseline freeze|check|report|evidence-paths` in tools/ledger/baseline.h and tools/ledger/baseline.cpp (+ dispatch in tools/ledger/reports_cli.cpp)
- [X] T013 [US2] Run the parity mode; record both verdicts per case in .autonomy/evidence/MG-839/parity.md; delete tests/scripts/test_baseline_check.py in the commit that switches governance.baseline_negative

## Phase 5: User Story 3 - CI run evidence (P2)

**Goal**: same refusals offline. **Independent test**: governance.ci_evidence.

- [X] T014 [P] [US3] Add fixture exports tests/ledger_cpp/fixtures/ci/{success,in_progress,failure,cancelled,malformed}.json and write tests/ledger_cpp/ci_evidence.cmake (cases: success fields, in_progress, failure, cancelled, commit mismatch with no file written, malformed, missing --from-json; parity mode runs scripts/ci_evidence.py too)
- [X] T015 [US3] Register governance.ci_evidence (driver) in tests/ledger_cpp/CMakeLists.txt replacing the line in tests/governance/CMakeLists.txt; see it fail before T016
- [X] T016 [US3] Implement `ci-evidence record` in tools/ledger/ci_evidence.h and tools/ledger/ci_evidence.cpp (no network; `recorded_by` = `mg_ledger ci-evidence`)
- [X] T017 [US3] Run the parity mode; append both verdicts to .autonomy/evidence/MG-839/parity.md; delete scripts/ci_evidence.py and tests/scripts/test_ci_evidence.py in the commit that switches governance.ci_evidence

## Phase 6: Polish and evidence

- [X] T018 Portability scan of the new files (no windows.h/objbase.h/comdef.h, no cmd/powershell) recorded in parity.md
- [X] T019 Update docs that name the deleted ci_evidence.py command (grep; engineering-owned docs and guides only: never docs/lab/paper or research-owned docs/lab pages such as docs/lab/process)
- [X] T020 Record the CTest name list after (`ctest -N`), diff against T001 (only added name governance.r6_ledger_cpp_evidence_diff) in parity.md
- [X] T021 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.owner_review|governance\.baseline_integrity|governance\.baseline_report|governance\.ci_evidence|governance\.r6_ledger_cpp_evidence_diff)"` reports Total Tests: 5
- [X] T022 Merge main (commit at once), Release build, run the named tests and the full Release ctest (-j 8, below normal); core-release skipped (B6, gate covers)
- [X] T023 Write evidence under .autonomy/evidence/MG-839/ (ledger-diff.md copied from the driver report, named-tests and full-suite summaries with command, exit code, log sha256, revision); checklist count 0
- [X] T024 Final P9 report

## Dependencies

Setup → Foundational → US1 → US2 (shares pyjson, dispatch, and the diff driver's baseline report part) → US3 → Polish.
US3 is independent of US1/US2 apart from T003.

## Parallel examples

T005 alongside T004; T014 alongside Phase 4 work.

## Implementation strategy

MVP = US1 (the two pages). Then US2, US3; each phase commits WIP.
