# Feature Specification: Long redaction test has enough time on shared CI machines

**Feature Branch**: `feat/mg-3518-3520-scoring-redaction`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-3520 (source RP-453): core.redaction_long_input has enough time on shared CI machines.
Record in the spec the longest time of the test on each CI system over at least five runs ...; the test limit must be at
least twice the longest, or the test is split. The input sizes are not made smaller."

Ledger acceptance (MG-3520): AC-1: The spec records the longest time on each CI system over at least five runs; the limit
is at least twice that, or the test is split. AC-2: The input sizes are not made smaller.

Source: research item RP-453, finding i32261: "core.redaction_long_input: 0.11 s locally but about 530 s on the CI runner
against a 600 s limit." That measurement was taken before MG-1031 replaced the regular-expression redaction passes (which
were quadratic with the Windows compiler's library) by a linear boundary scanner.

## Clarifications

### Session 2026-12-18

- Q: Is the margin watched automatically after this record (a new CI check)? → A: no; this is a one-time record. The test already prints its per-case and total times and fails in Release past 30 s total, which is far inside the 600 s limit.
- Q: Which time is "the test's time" on CI? → A: the seconds ctest reports for core.redaction_long_input in the CI log (wall time of the test process inside the parallel CI run).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The margin is measured, not assumed (Priority: P1)

A maintainer reading the redaction test's registration can see how long the test takes on each CI system and how much
room its time limit leaves, from a recorded measurement rather than a guess.

**Why this priority**: it is the item's whole acceptance; an unrecorded margin is what let the earlier 530 s run go
unnoticed.

**Independent Test**: the spec's measurement table lists each CI system with at least five runs and its longest time, and
the registered limit is at least twice each longest time.

**Acceptance Scenarios**:

1. **Given** the CI logs of recent completed runs, **When** the test's own "Passed N sec" line is read from each,
   **Then** the spec records, per CI system, the number of runs read and the longest time.
2. **Given** the registered limit, **When** it is compared with each system's longest time, **Then** it is at least twice
   that time; otherwise the test is split.
3. **Given** the test registration, **When** a maintainer reads it, **Then** a comment there points at this record.

### User Story 2 - The test keeps its full inputs (Priority: P1)

The test keeps checking redaction on the same long inputs, so the margin is not bought by testing less.

**Why this priority**: the ledger forbids making the inputs smaller (AC-2).

**Independent Test**: the input sizes in the test source are the ones listed below, unchanged by this item.

**Acceptance Scenarios**:

1. **Given** the test source after this item, **When** its cases are read, **Then** the input sizes are 50,000
   characters (case 1), 200,000 (cases 2 and 3), 1,200,000 (cases 4 and 6) and 8 MiB plus one byte (case 7).

### Edge Cases

- A CI system with fewer than five runs that reached the test (the macOS job failed earlier in several runs): read further
  back until five runs with the test's line are found; runs without the line are not counted.
- A run that failed for another reason but ran the test still counts (the test's own line is what is read).
- If a later measurement exceeds half the limit, this record no longer holds and the test is split (a new item).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The spec MUST record, for windows-ci, linux-ci and macos-ci, at least five completed runs' times for
  core.redaction_long_input, read from each run's CI log, with the run ids, the date range and the longest time.
- **FR-002**: The registered time limit MUST be at least twice the longest recorded time on every CI system, or the test
  MUST be split.
- **FR-003**: The input sizes of the test's cases MUST NOT be reduced; this item changes nothing in the test source.
- **FR-004**: The test registration MUST carry a short comment naming this record and the measured margin.

### Key Entities

- **Measurement**: CI system, run id, commit, date, the test's reported seconds.

## Measurement record (FR-001)

Method: `gh run list --workflow <wf> --limit 30` (completed runs with conclusion success or failure), then for each run
`gh run view <id> --log` and the line `core.redaction_long_input ... Passed N sec`. Read on 2026-12-18 (runs from
2026-12-15 to 2026-12-18 on main and platform/macos-arm64).

| CI system  | Runs with the test's line | Longest (s) | Run with the longest | Limit (s) | Limit / longest |
|------------|---------------------------|-------------|----------------------|-----------|-----------------|
| windows-ci | 17 of 18                  | 0.69        | 50188587434          | 600       | > 800           |
| linux-ci   | 16 of 16                  | 0.31        | 50117444156          | 600       | > 1900          |
| macos-ci   | 7 of 14                   | 0.13        | 49618506323          | 600       | > 4600          |

All times (s). windows-ci: 0.14, 0.19, 0.14, 0.69, 0.61, 0.50, 0.18, 0.18, 0.19, 0.19, 0.18, 0.14, 0.25, 0.26, 0.13, 0.25,
0.28. linux-ci: 0.16, 0.14, 0.09, 0.11, 0.10, 0.06, 0.14, 0.12, 0.10, 0.12, 0.17, 0.25, 0.18, 0.05, 0.17, 0.31. macos-ci:
0.08, 0.10, 0.09, 0.06, 0.10, 0.08, 0.13. Runs without the line: one windows-ci run and seven macos-ci runs stopped before
the test step.

Result: the 600 s limit is more than 800 times the longest time on every system, far above the required factor of two, so
the test is not split and the limit is not changed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the three CI systems has at least five recorded runs and a longest time in this spec.
- **SC-002**: The limit divided by each longest time is at least 2 (measured: more than 800).
- **SC-003**: The input sizes of the test's six sized cases equal those of User Story 2 (50,000; 200,000 twice;
  1,200,000 twice; 8 MiB plus one byte).

## Assumptions

- The recent runs reflect the current scanner (MG-1031 merged before 2026-12-15); the 530 s figure of RP-453 belongs to
  the regular-expression passes that MG-1031 removed.
- The test's in-process checks (case 6 under 2 s, total under 30 s in Release) stay as they are.
