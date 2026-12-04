# Tasks: RP-166 Gate-time and CI profile

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/report-contract.md, quickstart.md
**Tests**: no automated test tasks requested; reproducibility is checked by a rerun (T014).

## Phase 1: Setup

- [X] T001 Create output folders docs/lab/eng-support/ and docs/lab/eng-support/tools/
- [X] T002 Save read-only CI data: `gh run list --workflow windows-ci --limit 100 --json ...` to the scratchpad ci.json, and `gh run view <id> --log-failed` for each failed run to scratchpad fail/<id>.log (no file in the repo)

## Phase 2: Foundational

- [X] T003 Write manifest and ctest-log parsers (GateRun, GateStep, CtestLog, TestResult; "duration_s numeric >= 0", full suite ">= 500 tests") in docs/lab/eng-support/tools/rp166_gate_profile.py

## Phase 3: User Story 1 - gate time (P1)

- [X] T004 [US1] Add per-step table (runs, median, latest, max, sources) and round trend buckets (R1-2 < 20261130T120000Z <= R3 < 20261202T000000Z <= R4/5) in docs/lab/eng-support/tools/rp166_gate_profile.py
- [X] T005 [US1] Add top-30 Release and core test tables plus serial-sum vs real-total in docs/lab/eng-support/tools/rp166_gate_profile.py
- [X] T006 [US1] Add gates-per-day count (manifests with test-release, 2026-12-01..03) in docs/lab/eng-support/tools/rp166_gate_profile.py

## Phase 4: User Story 2 - serial and flaky (P2)

- [X] T007 [US2] Add RUN_SERIAL scan of tests/**/CMakeLists.txt and *.cmake with times from the latest full log in docs/lab/eng-support/tools/rp166_gate_profile.py
- [X] T008 [US2] Add flaky candidate tiers A (same revision) and B (different revisions, test base name not in `git diff --name-only`) across all ctest logs in time order in docs/lab/eng-support/tools/rp166_gate_profile.py

## Phase 5: User Story 3 - CI (P3)

- [X] T009 [US3] Add CI summary (conclusions, duration median/max with run ids, superseded cancels, failure cause per failed run) from ci.json and fail/*.log in docs/lab/eng-support/tools/rp166_gate_profile.py

## Phase 6: User Story 4 - proposals (P1)

- [X] T010 [US4] Run the script per quickstart.md and capture tables to the scratchpad
- [X] T011 [US4] Write docs/lab/eng-support/gate-time-profile.md with sections 1-8 of contracts/report-contract.md, the input cut-off (FR-013), and >= 5 ranked proposals (saving per gate and per day, risk, acceptance criteria, evidence)

## Phase 7: Polish

- [X] T012 Scan docs/lab/eng-support/gate-time-profile.md: every numeric row has a source; no forbidden words; no attribution lines
- [X] T013 Confirm `git status --short` in C:\GIT\MidiGenesis shows nothing written by this feature (SC-005)
- [X] T014 Rerun the script and diff against the captured tables (SC-004)
- [X] T015 Write specs/rp-166-gate-time-profile/status.md

## Dependencies

T001-T003 before all stories; US1-US3 tasks edit one file, so run sequentially; T010-T011 after T004-T009; polish last.

## Parallel opportunities

T002 (gh queries) can run while T003 is written.

## Implementation strategy

MVP = US1 tables; then US2, US3; proposals last since they rest on all tables.

## Phase 8: Convergence

- [X] T016 Write specs/rp-166-gate-time-profile/status.md (T015 was ticked before the file existed) per tasks: T015 (missing)
