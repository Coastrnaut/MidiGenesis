# Feature Specification: auto fresh end-to-end test steady under load (MG-4875)

**Feature Branch**: `fix/mg-4875-kill-points` (from c4f3744e99)
**Created**: 2026-12-25
**Status**: Draft
**Input**: Ledger MG-4875 "AC-1: the test passes under -j 8 load | AC-2: its output is kept when it fails"; the Mac's
reproduction and test-only patch (docs/lab/macos.md on platform/macos-arm64 at d83d00b380, entry 2026-12-25 21:27 EST).

## Background

`cli.group4.auto_fresh_end_to_end` kills `studio auto run` at the 1st to 12th change it sees in the project folder and
requires that at least one killed start had already stored its run ("a kill after a write"). The watcher counts changes
between two looks. Under load several changes fall into one look (3 to 5 seen instead of 5 to 8), so either every kill
lands before the run is stored or the run ends before the kill. The test then fails with "no killed start had stored its
run": the Mac saw 20 of 352 copies red at 24 and 48 copies at once. The red Windows and Linux gate runs show the same text.
No product check failed in any copy (no broken chain, no changed log, no wrong answer): the fault is in the test.

## Clarifications

### Session 2026-12-25

- Q: May the test keep starting runs until the condition holds? → A: Yes, bounded: after the twelve points, at most 40
  more starts at changes 3 to 6, stopping as soon as a killed start had stored its run (reversible lead decision, the Mac's
  patch; 448 of 448 green there, at most 6 extra starts).
- Q: Is the requirement itself weakened? → A: No: the same final check still fails when no killed start stored its run
  after the extra starts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The gate's product guard does not fail by chance (Priority: P1)

The person running the gate gets the same verdict from this test whatever the machine load, as long as the product holds.

**Independent Test**: run the test many times at once (8, 24, 48 copies) and count red copies.

**Acceptance Scenarios**:

1. **Given** the product at c4f3744e99 and 48 copies of the test at once, **When** all finish, **Then** none is red.
2. **Given** a product that never stores a run before a kill can land, **When** the test runs, **Then** it still fails
   with "no killed start had stored its run" after its extra starts.
3. **Given** a failing copy, **When** it ends, **Then** its work folder (every start's own kill folder) and its printed
   lines are kept for reading.

### Edge Cases

- A start that ends by itself, or is refused with a named error, counts as before.
- Extra starts stop at 40 so the test always ends within its time limit (900 s).

## Requirements *(mandatory)*

- **FR-001**: After the twelve kill points, the KILL step MUST make further starts killed at changes 3, 4, 5, 6 in turn,
  checking before each whether the stored runs outnumber the finished starts, and stop when they do or after 40 more.
- **FR-002**: Each start MUST have its own kill folder, numbered by start, so no start's evidence overwrites another's.
- **FR-003**: The final checks MUST be unchanged: at least one start killed, more stored runs than finished starts, every
  stored run with an intact chain and finished or named unfinished, run 1's log unchanged, the reference answer after.
- **FR-004** (AC-2): the work folder MUST be cleared only at the start of the test, so a failing run's files stay.

## Success Criteria *(mandatory)*

- **SC-001**: 0 red copies out of at least 192 under 48 copies at once (the Mac's load), and in the gate under -j 24.
- **SC-002**: A copy needs at most 52 starts in the KILL step.

## Assumptions

- Test-only change; no product file changes.
- The Mac's count (448 of 448) is its own measurement on c4f3744e99; Windows confirmation comes from gate 7.
