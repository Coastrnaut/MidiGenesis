# Feature Specification: Reach the speed targets of the kill census and the catalog sufficiency check

**Feature Branch**: `feat/g-perf-bench`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3821, AC-1: "in a gate, the longest kill census shard takes at most 70 s (68-120 s after MG-1200) and catalog
sufficiency at most 90 s (108 s after MG-1200), with the same cases, assertions and planted failures; if a target can't be
reached without dropping checks, the measured floor and the reason are recorded instead. Tests
cli.r6_studio_script_kill_census, _2, _3, _4 and cli.r6_studio_catalog_sufficiency [fail: planted: a case is skipped to
save time]"

## Background

MG-1200 split the kill census and gave the catalog check a pool, but missed its SC-002. The gate logs of 2026-12-20 and
2026-12-21 show the longest shard at 74 to 205 s and the catalog check at 105 to 297 s, depending on what else the machine
does (evidence/timing.md). Both tests spend their time starting short child programs, each through an extra command shell.

- **case**: one kill, planted failure or per-line run of the census; one example, invalid input or ablation request of the
  catalog check.
- **tally**: the count of cases a test really ran, compared with the count its inputs require.
- **in a gate**: read from the test log of a full gate run, one run per test, never the best of several.

## Clarifications

### Session 2026-12-21

- Q: May the targets be met by adding more test names (more shards)? → A: No; the ledger names five tests, and a sixth would
  only hide the time. Songs run side by side inside a shard instead (FR-003, FR-004).
- Q: Do the shell examples of the catalog move to a direct start as well? → A: No; MG-1200 keeps them on the shell, and
  they are 28 of about 770 child programs (FR-002).
- Q: How is the skipped case proven, once or in every run? → A: Both: a temporary build with a case left out, recorded in the
  evidence (SC-003), and a check of the tally rule in every run (FR-007).
- Q: Does a slow run fail the test? → A: No; the time is printed as a reading. A timing verdict on a shared machine would
  fail for reasons outside the test (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The two slowest checks end within their targets (Priority: P1)

The lead runs a gate. The four census tests and the catalog check do the same work as before and end sooner.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: run the five tests together beside other load, compare their printed counts with the counts before the
change, and read their times.

**Acceptance Scenarios**:

1. **Given** the five tests, **When** they run, **Then** their printed counts equal the counts before the change.
2. **Given** a gate, **When** its test log is read, **Then** the longest census shard takes at most 70 s and the catalog
   check at most 90 s, or the measured time and the reason for the miss are recorded.
3. **Given** a finished test, **When** its output is read, **Then** it says how long it took, so a miss is seen without a
   second run. The time never decides pass or fail.

---

### User Story 2 - A skipped case fails the test (Priority: P1)

Somebody makes a test faster by leaving a case out. The test fails and names what is missing.

**Why this priority**: it is the planted failure of the acceptance criterion.

**Independent Test**: leave one case out of each test in a temporary build; both fail naming the shortfall.

**Acceptance Scenarios**:

1. **Given** a census shard that skips one case of one song, **When** it ends, **Then** it fails and names the kind of
   case, the count it ran and the count required.
2. **Given** a catalog check that skips one example or request, **When** it ends, **Then** it fails the same way.
3. **Given** each normal run, **When** the tally check is tried on a tally with one case taken away, **Then** it reports
   the shortfall; if it did not, the test fails.

### Edge Cases

- Two songs of a shard run at the same time: each has its own folders, and the report keeps song order.
- A child program ends abnormally or cannot start: the case fails as before and is never run again or skipped.
- A song fails before its cases (import, copy, reference run): that failure is reported, and the tally names the cases that
  did not run.
- A child program hangs: it is stopped after 600 s and its case fails.
- The machine is busy: the times grow, the result does not change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every case, seed, song, example, request, assertion and expected value of the five tests MUST stay as it is.
- **FR-002**: Child programs MUST be started directly, without a command shell between, wherever the shell is not part of
  what is tested; the catalog's shell examples keep their shell.
- **FR-003**: A census shard MUST run up to 3 of its songs at the same time. Results MUST be reported in song order.
- **FR-004**: No test MUST have more than 4 child programs running at once, and each MUST declare to the test runner how
  many it uses, so the runner does not overbook the machine.
- **FR-005**: The census MUST compare its tally with what its songs require: for each song 5 line kills, 2 commit kills, 2
  planted failures, 1 per-line run and 1 reference run. A shortfall or surplus MUST fail the test and name the kind and
  both counts.
- **FR-006**: The catalog check MUST compare its tally with counts taken from the catalog itself: examples for each host
  (run plus skipped on the core host), invalid inputs, and ablation requests. Every planned case MUST have been run exactly
  once. A difference MUST fail the test and name the kind and both counts.
- **FR-007**: Each normal run MUST prove its tally check on a tally with one case taken away.
- **FR-008**: Each test MUST print its duration beside its target, marked as a reading. The reading MUST NOT decide pass
  or fail, and no case may be repeated or timed as the best of several runs.
- **FR-009**: The evidence MUST list the time of every run measured, before and after, with the load on the machine. A
  missed target MUST be recorded as a miss with the measured floor and the reason.

### Key Entities

- **Tally**: kind of case, count required, count run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a gate the longest census shard takes at most 70 s and the catalog check at most 90 s, or the miss is
  recorded under FR-009.
- **SC-002**: The summed counts equal those before the change: 24 songs, 216 atomic runs, 24 per-line runs, and 100% of the
  catalog's examples, invalid inputs and ablation requests.
- **SC-003**: One case left out of each test makes that test fail (2 of 2 planted faults).

## Assumptions

- A gate can be run only by the lead. This feature measures the five tests together beside the load of other agents; the
  gate's own times are read from the next batch gate and are not claimed before.
- The counts of the catalog check follow the catalog, which grows; they are therefore derived, not written down as numbers.
- The product is not changed.
