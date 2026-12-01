# Feature Specification: MG-551 Performance gate

**Feature Branch**: `551-mg-551-performance-gate`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-551 Performance gate: Run reproducible native benchmarks and regression thresholds. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Record results and blockers; performance claims tied to hardware/settings. Preserve existing functionality and approved Round 3 decisions."

**Context**: The performance phase produced seven native benchmarks with recorded reports on this host: studio baseline
(MG-542), stress fixtures (MG-543), frame budget (MG-544), interaction latency (MG-545, re-recorded after the
drag-release fix), workspace scale (MG-546), memory budgets (MG-548) and startup/resume (MG-550), plus the Qt-free
job-scheduler and render-fallback checks (MG-547, MG-549). Each has its own checker, but nothing runs them together,
nothing compares a new run with the recorded one, and the section 7 targets (100k-note visible rendering p95 <= 16.7 ms
on a documented reference host, <= 33 ms fallback, <= 100 ms input feedback) are reported per feature only.

## Clarifications

### Session 2026-12-01

Resolved autonomously as documented, reversible defaults; no owner blocker.

- Q: What does "reproducible" mean here? → A: One PowerShell runner (`scripts/run-performance-gate.ps1`) runs every benchmark with fixed arguments from a Release build into a new timestamped folder, records the command lines, source revision, host metadata and load, and then runs every checker; a second run on the same host gives a comparable report (variance is recorded, not hidden).
- Q: What is a regression threshold? → A: Per metric, the recorded baseline value (from the reports committed by MG-542..MG-550) and an allowance: a fresh p95 regresses when it exceeds baseline x 1.5 + 5 ms (time) or baseline x 1.25 + 16 MB (memory). Load is recorded; a regression measured on a loaded host is flagged "loaded host" rather than suppressed.
- Q: How are the section 7 targets reported? → A: As met/missed per metric with the measured value and the host, never as a general claim; this host is not a designated reference host (owner-pending), so a met target is "met on this host", and the 16.7 ms target is stated as not verifiable on a reference host.
- Q: What are blockers? → A: Listed explicitly: no designated reference host; hardware GPU, remote desktop and RemoteFX validation owner-pending (MG-429/MG-549); notes1m targets missed (release, zoom); the measured notes100k whole-song zoom miss (MG-544); operations that failed outright in a recorded report (MG-550 found that a 1,000,000-note .mgproj cannot be imported) are blockers, not metrics.
- Q: Does CTest run the benchmarks? → A: No (minutes to tens of minutes); CTest runs the gate checker on fixtures (regression detected, missing metric, hardware missing) and on the recorded gate run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One command reproduces the performance evidence (Priority: P1)

The owner runs the gate on a host; every benchmark runs with the recorded arguments, every report is checked, and one
summary states each metric's value, its baseline, regression yes/no, the section 7 target result, the host and the load.

**Independent Test**: Run the runner (or a quick mode) and the gate checker; the summary covers every metric of the
manifest; host metadata present.

### User Story 2 - A regression is caught (Priority: P1)

A fresh run whose interaction p95 doubled is flagged as a regression with the metric, baseline and value.

**Independent Test**: Checker on a fixture with a doubled p95 reports the regression; on the recorded run reports none
or only those that actually regressed.

### User Story 3 - Claims stay tied to hardware and settings (Priority: P1)

Every value in the summary names the host (CPU, cores, memory, OS, Qt, build), the render path and platform where
relevant, and the load; the summary lists blockers and owner-pending checks.

### Edge Cases

- A benchmark fails or times out: the gate is incomplete, the metric is "not measured" with the reason; never a pass.
- A metric present in the baseline but missing in the run: reported as missing (gate incomplete).
- Host differs from the baseline host: comparisons are labelled "different host" and not counted as regressions.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A metric manifest MUST list every gated metric (id, source report, extraction, unit, baseline, allowance, optional section 7 target).
- **FR-002**: `scripts/run-performance-gate.ps1` MUST run the benchmarks with fixed arguments from the Release build into a new timestamped folder and record commands, revision, metadata and exit codes.
- **FR-003**: `scripts/performance_gate.py` MUST extract the metrics of a run, compare them with the baselines, report regressions, target results, missing metrics, host differences and blockers, and write a summary (JSON + markdown).
- **FR-004**: The checker MUST refuse summaries without host metadata or with a target claim but no measured value (fixture-tested).
- **FR-005**: The recorded gate run on this host MUST be committed with its summary and registered in CTest.

### Non-functional requirements

- **NFR-001**: No new C++ in the studio; tools and checkers only (Python, PowerShell).
- **NFR-002**: Values reported as measured; this host is not a reference host.
- **NFR-003**: Existing performance tests stay green.

### Non-goals

- New optimisations; a designated reference host; CI execution of the benchmarks.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of manifest metrics appear in the summary with value or a "not measured" reason.
- **SC-002**: The fixture with a doubled p95 is flagged; the fixture without host metadata is refused.
- **SC-003**: Every section 7 target in the summary carries the measured value and the host.

## Assumptions

- Baselines are the reports recorded on this host by MG-542..MG-550 (revision of this branch).
