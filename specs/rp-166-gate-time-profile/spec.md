# Feature Specification: RP-166 Gate-time and CI profile

**Feature Branch**: research/paper (no new branch)
**Feature directory**: specs/rp-166-gate-time-profile
**Created**: 2026-12-03
**Status**: Draft
**Input**: Research ledger feature RP-166. Profile engineering's local gate and GitHub CI time and flakiness so engineering can shorten its build-test cycle. Research-only: no product code, no MG ids.

## Clarifications

### Session 2026-12-03

Answered by the research agent with documented defaults (no owner questions needed; all choices reversible).

- Q: Which runs count as "gates" for the step table and the trend? → A: Only run-gates.ps1 manifests (`manifest.json` with a `steps` array); ad-hoc agent logs are used only as flaky-pair evidence and labelled "ad-hoc".
- Q: In what unit are proposal savings stated? → A: Minutes per lead gate, plus minutes per day using the measured gate count per day from the manifests of 2026-12-01..2026-12-03.
- Q: When does a fail-then-pass in different revisions count as flaky? → A: Listed as a "candidate" tier B when the revisions differ and the test's name is not among files changed between the two revisions (git log of the shared object store, read-only); tier A is same revision. Neither tier is called confirmed flaky.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where gate time goes (Priority: P1)

The engineering lead wants to know how long each gate step (configure, build-debug, build-release, test-release, core-configure, core-build-release, core-test-release) takes, how that changed over the rounds, and which tests dominate the test steps, so the lead knows which step to attack first.

**Why this priority**: The gate is serialized in the lead thread and holds every batch merge; it is the largest single wait in the cycle.

**Independent Test**: Open docs/lab/eng-support/gate-time-profile.md and find a per-step table (median, latest, maximum, run count) with a trend column, and a top-30 slowest-test table, each row naming its source manifest or log.

**Acceptance Scenarios**:

1. **Given** the gate manifests under the shared checkout's `.autonomy/evidence/*/*/manifest.json`, **When** the profile script runs, **Then** the report lists every gate step with run count, median, latest and maximum seconds and the manifest path of the latest and maximum runs.
2. **Given** the latest full ctest log of the Release suite, **When** the script parses it, **Then** the report lists the 30 slowest tests with seconds and source log, plus the sum of per-test times (serial cost) against the "Total Test time (real)" line (parallel wall time).

---

### User Story 2 - Know which tests are flaky or serial bottlenecks (Priority: P2)

The lead wants a list of tests marked RUN_SERIAL with their cost, and of flaky candidates: tests that failed in one gate and passed in a rerun or the next gate on the same source revision, or that failed in a gate and passed in the next gate where the test's sources did not change.

**Why this priority**: A flaky failure costs a full re-gate; a serial test extends the critical path of the parallel suite.

**Independent Test**: The report has a RUN_SERIAL table (test, seconds, source) and a flaky-candidate table (test, failing log, passing log, revision relation).

**Acceptance Scenarios**:

1. **Given** the test CMake files (read only), **When** the script searches for RUN_SERIAL, **Then** every serial test appears with its time from the latest ctest log, or "not in log".
2. **Given** two ctest logs on the same source revision where a test failed in the first and passed in the second, **When** the script compares them, **Then** that test is listed as a flaky candidate with both log paths.

---

### User Story 3 - Understand CI time, cancellations and failures (Priority: P3)

The lead wants windows-ci run durations, the number of runs cancelled because a newer push superseded them, and the causes of failed runs.

**Why this priority**: CI is not blocking per the runbook, but red CI must be fixed and minutes are spent on superseded runs.

**Independent Test**: The report has a CI table built from `gh run list` with run ids, median and maximum duration, counts by conclusion, superseded-cancel count and a failure-cause table naming run ids.

**Acceptance Scenarios**:

1. **Given** read-only `gh run list --workflow windows-ci --limit 100` JSON, **When** the script summarizes it, **Then** the report shows counts per conclusion and duration statistics with the run ids of the extremes.
2. **Given** failed runs, **When** their failed-step logs are read with `gh run view --log-failed`, **Then** each failure gets a short cause category with its run id.

---

### User Story 4 - Act on ranked proposals (Priority: P1)

The lead wants at least five ranked proposals, each with an expected saving in minutes per gate or per day, a risk, and acceptance criteria an engineering feature could adopt.

**Independent Test**: The report's proposal section has at least 5 numbered items, each with saving, risk, acceptance criteria and the measured numbers it rests on.

**Acceptance Scenarios**:

1. **Given** the measured tables, **When** the proposals are written, **Then** each saving is derived from a table number cited by source and the ranking is by expected saving divided by risk.

### Edge Cases

- A manifest step without `duration_s` or a resumed run (steps reused): counted once, with the reused step skipped.
- A gate whose test step failed: durations still counted; failing tests feed the flaky analysis.
- Gate step names changed across rounds (test-debug, core-build, core-test retired): reported as historical rows.
- `gh` unavailable or unauthenticated: the CI section states "not measured" with the error, and no numbers are invented.
- Ctest logs from feature agents' targeted runs (`-R`): excluded from the full-suite serial/parallel totals (a full suite has more than 500 tests), still usable for flaky pairs.
- Clock skew or overlapping gates: wall time is reported as measured; contention is noted, not corrected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The profile MUST report, for each gate step name found in the manifests, the run count, median, latest and maximum duration in seconds and minutes, and the manifest path of the latest and the maximum run.
- **FR-002**: The profile MUST show the trend of each current gate step across the runs in time order (per-round medians: Round 1-2 before 2026-11-30T12:00Z, Round 3, Round 4/5 from 2026-12-02).
- **FR-003**: The profile MUST list the 30 slowest tests of the latest full Release ctest log and of the latest full core ctest log, with seconds and source log path.
- **FR-004**: The profile MUST report the serial cost (sum of per-test times) and the parallel wall time ("Total Test time (real)") of the latest full suites, and the ratio.
- **FR-005**: The profile MUST list every test marked RUN_SERIAL in the test CMake files with its time, and the summed serial cost.
- **FR-006**: The profile MUST list flaky candidates: (a) a test that failed and then passed on the same source revision; (b) a test that failed in one gate and passed in the next gate. Each row names both log paths and its tier: tier A same source revision, tier B different revisions where no changed file path contains the test's base name; no row is called confirmed flaky.
- **FR-007**: The profile MUST summarize the last up to 100 windows-ci runs: counts per status/conclusion, median and maximum duration with run ids, number of cancelled runs superseded by a newer run on the same branch, and failure causes per failed run id.
- **FR-008**: Every number in the report MUST name its source: a manifest/log path relative to the shared checkout, a CMake file, or a CI run id.
- **FR-009**: The report MUST contain at least 5 ranked proposals, each with expected saving in minutes per lead gate and per day (gates per day measured from the 2026-12-01..03 manifests), risk (low/medium/high with reason), and testable acceptance criteria.
- **FR-010**: The work MUST be read-only toward the shared checkout and GitHub: no writes to C:\GIT\MidiGenesis, no builds or gates, only read-only `gh` queries, no provider or network calls otherwise, and no credential files (claude-api.txt, openalex_key) opened.
- **FR-011**: Helper scripts MUST live under docs/lab/eng-support/tools/rp166_*.py, run with `python -I`, use only the standard library, and be re-runnable to regenerate the numbers.
- **FR-012**: The report MUST state measurement limits (machine contention, incremental vs clean builds, missing manifests).
- **FR-013**: The report MUST state its input cut-off: the newest manifest run id and the newest CI run id read.

### Key Entities

- **Gate run**: one manifest.json (feature, run id, source revision, steps with name, exit code, duration).
- **Ctest log**: a step log with per-test lines (index, name, result, seconds) and a real total.
- **CI run**: a windows-ci run (id, head sha, branch, event, status, conclusion, created/updated times).
- **Flaky candidate**: test name plus a failing log and a later passing log.
- **Proposal**: rank, title, saving minutes, risk, acceptance criteria, evidence references.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of numbers in the report carry a source reference (file path or run id).
- **SC-002**: The per-step table covers all 7 current gate steps; the test tables have 30 rows each where the suite has at least 30 tests.
- **SC-003**: At least 5 proposals, each with a saving in minutes and at least 2 testable acceptance criteria.
- **SC-004**: Re-running the helper scripts on the same inputs reproduces the same numbers.
- **SC-005**: Zero files written outside docs/lab/eng-support/ and specs/rp-166-gate-time-profile/.

## Assumptions

- Gate history is the set of run-gates.ps1 manifests in the shared checkout's `.autonomy/evidence`; feature agents' ad-hoc logs are secondary inputs used only for flaky pairs and are labelled.
- The gate machine is shared with up to 8 agent builds, so wall times include contention; this is the real cycle time engineering experiences.
- "Superseded" means a run with conclusion cancelled for which a newer run of the same workflow on the same branch was created before the cancelled run ended.
- Failure causes are categorised from failed-step log text (compile error, test failure by name, infrastructure/runner, timeout).
- CMakePresets.json and test CMake files are read from the research worktree, which tracks main closely; differences are noted if found.
