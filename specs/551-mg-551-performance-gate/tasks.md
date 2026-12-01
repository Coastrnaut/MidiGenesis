# Tasks: MG-551 Performance gate

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/gate.md, quickstart.md
**Tests**: test-first (fixtures and a red phase before the gate script)

## Phase 1: Setup

- [x] T001 Create the metric manifest with baseline host, reports, metrics (baselines from the recorded MG-542..MG-550 reports) and blockers in docs/round3/performance/gate-manifest.json

## Phase 2: Foundational (tests first)

- [x] T002 [P] Create fixtures performance_gate_valid/no_host/missing_metric/false_target/hidden_regression.json in tests/fixtures/perf/
- [x] T003 Register perf.performance_gate_checker (selftest) and perf.performance_gate_record in tests/performance.cmake
- [x] T004 Record the red phase (checker absent, tests fail) in .autonomy/evidence/MG-551/red-phase.log

## Phase 3: User Story 1 - One command reproduces the evidence (P1)

**Independent test**: runner plus gate produce a summary covering every manifest metric with host metadata.

- [x] T005 [US1] Implement run/check/selftest modes (schema mg.performance.gate.v1, extraction by selector) in scripts/performance_gate.py
- [x] T006 [US1] Implement the runner (Release build, new run-<UTC> folder, commands, revision, exit codes, -Quick) in scripts/run-performance-gate.ps1
- [x] T007 [US1] Run the full gate on this host into .autonomy/evidence/MG-551/run-<UTC>/ and copy the summary to docs/round3/performance/gate.md

## Phase 4: User Story 2 - A regression is caught (P1)

**Independent test**: the doubled-p95 fixture is flagged; the hidden-regression fixture is refused.

- [x] T008 [US2] Apply the regression rule (time x1.5 + 5 ms, memory x1.25 + 16 MiB; different host not counted; loaded host labelled) in scripts/performance_gate.py

## Phase 5: User Story 3 - Claims tied to hardware and settings (P1)

**Independent test**: the no-host and false-target fixtures are refused; every target names value and host.

- [x] T009 [US3] Report targets as "met on this host"/"missed on this host" with host, load and render path, and list blockers, in scripts/performance_gate.py

## Phase 6: Polish

- [x] T010 [P] Write the research note (reusing S755, S756, S751) in docs/round3/research/performance-gate.md
- [x] T011 Run research_check, the perf and governance/docs tests, and record .autonomy/evidence/MG-551/verification.log

## Dependencies

T001 -> T002..T004 -> T005 -> T008, T009 -> T006 -> T007 -> T010, T011. US2 and US3 extend the script from US1.

## Parallel examples

T002 with T001 review; T010 while T007 runs.

## Implementation strategy

MVP is US1 (one summary per run); US2 and US3 are rules inside the same script, verified by fixtures.
