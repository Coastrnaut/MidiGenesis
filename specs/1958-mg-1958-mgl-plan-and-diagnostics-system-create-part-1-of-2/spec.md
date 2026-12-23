# Feature Specification: Loop refused and limit-stop counts, and an optional repeat-fail stop

**Feature Branch**: `feat/r7-g050-mgl`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1958 (CAP-0408, nearest MG-807). AC-1: "Use the existing loop bound (maxIterations) and record refused and
limit-stop counts per brief. The repeat-fail stop is a named option with its count recorded, off unless a run sets it.
Turning it on in a paid lane is a PM or owner run decision. No claim that compact plans improve songs".

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision.

- Q: When are two located faults "the same" for the repeat-fail stop? → A: Same check id, track and bar range.
- Q: Does a repair blocked by a lock or an excluded track count as refused? → A: Yes, it is a refusal by the repair itself.
- Q: Which rule wins when the iteration bound and repeat-fail both hold before an iteration? → A: The existing rules first
  (max_iterations is a limit stop); repeat-fail is checked last.
- Q: Which failures make up a repeat-fail run? → A: Iterations that located that fault and kept no candidate (refused or
  not better); a kept candidate or a different fault restarts the run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Counts of refused repairs and limit stops per brief (Priority: P1)

The system runs the autonomous check-repair-select loop on a song for a brief. Every run records how many of its repair
iterations ended with the candidate refused, whether the run stopped on a limit, whether it stopped on the repeat-fail
rule, and which brief it was run for. Researchers sum these counts over many runs per brief.

**Why this priority**: the acceptance asks for refused and limit-stop counts per brief; without them the loop's bound
cannot be read per brief.

**Independent Test**: run the loop offline on authored songs; read the counts of each run and the per-brief sums.

**Acceptance Scenarios**:

1. **Given** a loop run whose repair candidates are refused in k iterations, **When** the run ends, **Then** its counts
   show refused = k, and a candidate that was kept but not better is not counted as refused.
2. **Given** a run that ends because it reached the existing iteration bound or a budget rule, **When** it ends,
   **Then** its counts show one limit stop; a run that ends satisfied shows none.
3. **Given** runs for two briefs, **When** their counts are summed per brief, **Then** each brief gets the sum of its
   own runs only.

### User Story 2 - Repeat-fail stop as a named option, off by default (Priority: P2)

A run may set the repeat-fail stop: the loop stops when the same located fault failed that many iterations in a row
with no kept candidate. Without the option the loop behaves exactly as before.

**Why this priority**: the acceptance names the rule and requires it off unless a run sets it.

**Independent Test**: run the same authored song with and without the option; only the run with it stops on
repeat_fail, and its count shows it.

**Acceptance Scenarios**:

1. **Given** a run without the option, **When** the same fault fails every iteration, **Then** the run ends on the
   existing bound (max_iterations) and its step sequence is unchanged from before this feature.
2. **Given** a run with repeat-fail set to N, **When** the same fault fails N iterations in a row, **Then** the run stops
   with outcome repeat_fail and its counts show one repeat-fail stop and the option value N.
3. **Given** an option value outside 2..64, **When** the run starts, **Then** it is refused with the loop's options code
   before anything is written.

### Edge Cases

- The fault changes between iterations: the run of failures restarts at the new fault.
- A kept candidate resets the run of failures even when the same fault is located again.
- A run that never repairs (satisfied at once, or plan faults only) has refused = 0 and no limit stop.
- Runs without a brief id are summed under the empty id.
- A run that stops before any iteration on an existing rule (for example satisfied) has repeat-fail stop 0.
- An option value outside 2..64 is refused with `orch.auto.loop.options` before anything is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every loop run MUST record its counts: refused (repair iterations whose candidate was refused by the
  repair itself (including a lock or an excluded track), the re-check of earlier constraints or the recurrence guard), limit stop (1 when the run ended on
  max_iterations or one of the budget rules budget_requests, budget_seconds, budget_cost, budget_evaluations, else 0), repeat-fail stop (1 or 0), the repeat-fail option (or none) and the brief
  id the caller gave.
- **FR-002**: The loop MUST keep using its existing iteration bound (maxIterations, 1..64); no new bound is added.
- **FR-003**: A pure helper MUST sum the counts of many runs per brief id (runs, refused, limit stops, repeat-fail stops).
- **FR-004**: The repeat-fail stop MUST be a named stop rule `repeat_fail`, an option of 2..64 consecutive failures of
  the same located fault (same check id, track and bars) with no kept candidate, off unless a run sets it; it is checked after every existing rule, so runs without it are
  unchanged.
- **FR-005**: The studio `auto run` command MUST accept the option in its stop rules (`repeat_fail`), list the outcome
  `repeat_fail`, report the counts in its result, and use the hash of the brief file (or of the plan file without a
  brief) as the brief id.
- **FR-006**: No paid lane turns the option on; that is a PM or owner run decision. The `auto` group stays offline and
  mock only, and nothing is sent anywhere.
- **FR-007**: The feature makes no claim that compact plans, or this stop, improve songs; the counts are records only.
- **FR-008**: A test MUST cover the counts, the option off by default, the option on, and the per-brief sum, with
  planted faults (a not-better selection counted as refused; the option on by default) that the test detects.

### Key Entities

- **Loop counts**: brief id, refused, limit stop, repeat-fail stop, repeat-fail option; one per run.
- **Brief counts**: brief id, runs, refused, limit stops, repeat-fail stops; the sum over runs.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the authored runs, the recorded refused count equals the number of refused iterations in the run's
  steps, in 100% of runs.
- **SC-002**: Runs without the option produce the same outcome and step sequence as before the feature (0 changed).
- **SC-003**: A run with the option set to N stops after exactly N consecutive failures of the same fault.
- **SC-004**: Both planted faults are detected by the test.

## Assumptions

- The loop is the MG-758/761 autonomous loop; "refused" follows the loop's own refusal steps (repair code, re-check
  broken, recurrence over the ceiling); "not better" is a selection result, not a refusal.
- The brief id is a caller-provided label; the core does not compute it.
- Turning the option on in any paid lane stays a PM or owner decision outside this feature.
