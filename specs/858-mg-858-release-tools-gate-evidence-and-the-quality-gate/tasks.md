# Tasks: Release tools: gate evidence and the quality gate

**Input**: Design documents from `specs/858-mg-858-release-tools-gate-evidence-and-the-quality-gate/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

**Tests**: required (preamble S5, test-first). Named tests: governance.gate_evidence, governance.gate_evidence_negative,
governance.quality_gate, governance.r6_repo_check_batch_parity; kept name governance.quality_gate_negative.

## Phase 1: Setup

- [x] T001 Record the sorted Release test list before the switch in .autonomy/evidence/MG-858/ctest-names-before.txt
- [x] T002 Record every live caller of the two scripts and the harness (git grep) in .autonomy/evidence/MG-858/callers.txt

## Phase 2: Foundational

- [x] T003 Create the batch helper header tools/repo_check/checks/r6_283_util.h (fragment-built term/attribution/key matchers with Python `\b`, `\s` and ASCII case-insensitive semantics; NUL/LF list reader; file sha256 via tests/oracles/fileformat/sha256.h)

## Phase 3: User Story 1 - Recorded gate evidence (P1)

**Goal**: `mg_repo_check gate-evidence` gives the old verdicts; driver does the git/gh/cmake/ctest work.
**Independent test**: `ctest --preset windows-msvc-release -R "^governance\.gate_evidence"` (2 tests).

- [x] T004 [US1] Write the planted table first (26 defects, clean, flaky, no-list/no-CI, plus manifests-mode, unreadable ledger, BOM manifest) as the selfTest of tools/repo_check/checks/gate_evidence.cpp with stub rules; record the red run in .autonomy/evidence/MG-858/red-planted.log
- [x] T005 [US1] Implement manifests, verify, revisions and selftest modes in tools/repo_check/checks/gate_evidence.cpp (contract cli.md; exits 0/1/2; `--known-commits` required for manifests/verify)
- [x] T006 [US1] Write the driver cmake/GateEvidence.cmake (modes manifests, verify with opt-in CI=ON gh query, ctest-list, selftest; execute_process/file/string(JSON) only)

## Phase 4: User Story 2 - Committed quality report (P1)

**Goal**: `mg_repo_check quality-gate check|scan|run` gives the old verdicts and output.
**Independent test**: `ctest --preset windows-msvc-release -R "^governance\.quality_gate$"`.

- [x] T007 [US2] Write planted framework cases first in tools/repo_check/checks/quality_gate.cpp (mini root: report built by run from a synthetic JUnit, then tampers; scan edge inputs: upper-case term, NBSP between words, word-char before term, fake marker, bare key header, key block, credential names) with stub rules; red run appended to .autonomy/evidence/MG-858/red-planted.log
- [x] T008 [US2] Implement run, check and scan in tools/repo_check/checks/quality_gate.cpp (tables, evaluate, owner criteria, limitations, to_markdown, check_report; py::dumps(rep, 1, false) output)
- [x] T009 [US2] Write the driver cmake/QualityGate.cmake (tracked list and commit log when ROOT is the git top level, ctest -N json with the report's config, probe output and exit, ctest junit run for `run`)

## Phase 5: User Story 3 - Negative suite (P1)

**Goal**: the 13 harness cases run in C++ under governance.quality_gate_negative.
**Independent test**: `ctest --preset windows-msvc-release -R "^governance\.quality_gate_negative$"`.

- [x] T010 [US3] Write the 13 negative cases first against stub check rules (red run appended to .autonomy/evidence/MG-858/red-planted.log), then implement the `negative` mode (13 cases with the old needles; stale case only with `--registered`) in tools/repo_check/checks/quality_gate.cpp

## Phase 6: User Story 4 - Switch, parity, deletion (P2)

**Goal**: same test names, equal verdicts, old files gone, callers switched.
**Independent test**: `governance.r6_repo_check_batch_parity` passes; `git ls-files` lists none of the three files.

- [x] T011 [US4] Write the parity runner .autonomy/evidence/MG-858/parity_run.py (phase old with the scripts present, phase new after the report-string rename; cases per plan Design 8) and run phase old
- [x] T012 [US4] Register the four tests in tests/repo_check/batches/r6-283.cmake (driver tests joining MG_REPO_CHECK_REGISTRATIONS; old pass expressions and timeouts) and remove the old registrations from tests/governance/CMakeLists.txt and tests/regression/CMakeLists.txt
- [x] T013 [US4] Rename the two evidence strings in docs/lab/engineering/release/quality-gate.json and the header of docs/lab/engineering/release/quality-gate.md; run parity phase new; write .autonomy/evidence/MG-858/parity.md and tests/repo_check/parity/r6-283.json; record old/new wall times of governance.quality_gate and _negative in parity.md (SC-005, informational)
- [x] T014 [US4] Delete scripts/gate_evidence_check.py, scripts/quality_gate.py and tests/scripts/test_quality_gate.py in the switch commit; make scripts/final_reconcile.py define ATTRIBUTION/TERMS from its own fragments
- [x] T015 [P] [US4] Update live callers: docs/lab/engineering/process/regression-and-ci.md, docs/lab/engineering/release/release-readiness-gate.md, docs/lab/engineering/research/register/sources/S940.json, S941.json, S942.json, docs/lab/engineering/research/source-register.md, the comment in tools/repo_check/checks/handoff_text.h
- [x] T016 [US4] Record the Release test list after the switch in .autonomy/evidence/MG-858/ctest-names-after.txt and the diff in .autonomy/evidence/MG-858/ctest-names.diff (must be empty)

## Phase 7: Polish and final checks

- [x] T017 Grep the new files for Windows-only headers, `cmd`, `powershell` and process starts in C++ (FR-009) and for network calls (FR-010: no socket/HTTP code; `gh` only under CI=ON in cmake/GateEvidence.cmake); record in .autonomy/evidence/MG-858/portable-grep.txt
- [x] T018 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.gate_evidence|governance\.gate_evidence_negative|governance\.quality_gate|governance\.r6_repo_check_batch_parity)"` (named 4; the regex prefix also lists governance.quality_gate_negative) and run the named tests plus governance.quality_gate_negative and governance.r6_repo_check_helpers
- [x] T019 Core-release build and tests: skipped (B6, the lead's gate covers them)
- [x] T020 Merge main, Release build, full Release ctest (-j 8, below normal); evidence under .autonomy/evidence/MG-858/ (command, exit code, log sha256, revision)
- [x] T021 Checklist count 0 in specs/858-mg-858-release-tools-gate-evidence-and-the-quality-gate/checklists/*.md; slot clean; P9 report

## Dependencies

- T003 before T004-T010. US1 (T004-T006) and US2/US3 (T007-T010) are independent of each other.
- T011 phase old needs T005, T006, T008-T010 built and the old scripts present; T012-T014 in one switch commit after
  T011; T015-T016 after T014; Phase 7 last.

## Parallel examples

- T004-T006 (gate_evidence.cpp, GateEvidence.cmake) and T007-T010 (quality_gate.cpp, QualityGate.cmake) touch disjoint
  files; T015 docs edits are disjoint from code.

## Implementation strategy

MVP = US1 + US2 (both checks pass under their names); then the negative suite, then the switch with parity and deletion.
