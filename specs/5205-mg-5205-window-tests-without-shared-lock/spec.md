# Feature Specification: Window tests no longer wait for each other

**Feature Branch**: `perf/mg-5205-window-lock`
**Created**: 2026-12-26
**Status**: Draft
**Input**: MG-5205, build engineer's proposal of 2026-12-26 03:00 EST, accepted by the lead the same day.

## Background

The gate is the test run every change passes before it reaches the main version. In gate 7 (2026-12-26, 9afc6dc16a) its
tests took 3,162 s. For the last 2,141 s only one test ran at a time. 961 s of that were tests that must run alone.
1,175 s were 438 window tests queueing for one shared lock, `qt-offscreen`.

The lock is from 2026-12-10 (MG-1197): the window tests shared one settings store and one set of data folders. Since
2026-12-20 each QtTest program has its own of both, and the lock was removed from the tests of that day. Tests written
later copied it from their neighbours. Of the 117 programs that hold it, 91 already run in full without it in every gate.

## Clarifications

### Session 2026-12-26

No one was asked; these are recorded defaults (CLAUDE.md, work autonomously). Each can be changed by the lead.

- Q: What do "beside other tests" and "a busy machine" mean in the proof runs? → A: As in MG-4181: one run of the changed tests with 8 at a time, while two more runs of other tests with 8 at a time keep the machine busy.
- Q: Do the tests whose program already runs without the lock in every gate need the five runs too? → A: Yes, all changed tests; they are cheap, and only then is SC-003 simple.
- Q: What if a changed test fails for a reason that has nothing to do with running side by side? → A: It gets the lock back first. The lock goes again only when the cause is named and the five runs pass.
- Q: How are "window tests that wait only for each other" counted in SC-004? → A: Tests at the end of the test step that start when nothing else runs, are not set to run alone, and hold the lock.

### Session 2026-12-30 (main at cbf88a195b, after the outside reading of the same day)

- Q: What about the window tests written since gate 7? → A: They follow the same rule. 625 more lose the lock. studio.mg4856_opening_is_safe and studio.startup_own_profile start the real studio program and keep it, so 20 tests keep it now.
- Q: And the tests main gained up to d42fac0dee (2026-12-31)? → A: One more held the lock, backlog.rr05_0014.ac01_view_back_bar12. Its program has its own folders, so it loses the lock: 1066 without it, 20 with it.
- Q: Why do the real-program tests keep the lock when each has a profile of its own (MG-5234)? → A: As the careful choice, not because of a known clash. studio.startup, studio.startup_classic, studio.startup_unknown_shell and release.offline_smoke start the program too and have never held the lock. Freeing the five is a later decision.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The gate ends sooner (Priority: P1)

The lead starts a gate and gets the answer sooner, because window tests run beside each other.

**Why this priority**: it is the larger half of the one-at-a-time part.

**Independent Test**: compare the time that locked window tests add to the one-at-a-time part, in a gate before and one after.

**Acceptance Scenarios**:

1. **Given** a window test whose program has its own settings and data folders, **When** the suite is scheduled, **Then** it doesn't wait for another window test.
2. **Given** a test on the list of FR-003, **When** the suite is scheduled, **Then** it never runs beside another test on that list, and the reason is written at its registration.

### User Story 2 - The results stay trustworthy (Priority: P1)

A builder can rely on a green or red window test as before.

**Why this priority**: a faster gate that fails by chance costs more than it saves.

**Independent Test**: five runs in a row of all changed tests beside other tests, reruns off.

**Acceptance Scenarios**:

1. **Given** the changed tests and a busy machine, **When** each runs five times beside others with reruns off, **Then** every run passes.
2. **Given** a changed test that fails once in those runs, **When** the result is judged, **Then** it gets the lock back with the failure as its reason, whether or not the failure can be repeated.

### User Story 3 - The lock doesn't come back by copying (Priority: P2)

A builder who copies an old registration with the lock is told so.

**Why this priority**: that is how the queue grew to 456 waiting tests.

**Independent Test**: add the lock to one window test and run the guard.

**Acceptance Scenarios**:

1. **Given** a new window test with the lock that is not on the short list, **When** the guard runs, **Then** it fails and names the test and the file.
2. **Given** the tests on the short list, or the lock's name in a comment, **When** the guard runs, **Then** it passes.

### Edge Cases

- A test that must run alone and also held the lock keeps running alone; only the lock, which had no effect there, goes.
- Shared places that remain: the Documents folder, the general data folder and the lock of the key store, which has one name for the whole computer and is held for moments. Each run has a temporary folder of its own since MG-4426. A changed test that turns out to use a fixed name there gets the lock back or a folder of its own.
- On Linux and macOS the same registrations apply; a failure there is judged as in User Story 2.
- The guard finds no registration that names the lock at all: it fails, because it then read nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A list MUST name every test that held the lock in gate 7 or on main at d42fac0dee, its program, its time in gate 7 if it ran there, the decision and the reason.
- **FR-002**: The lock MUST be removed from every test whose program has its own settings and data folders.
- **FR-003**: The lock MUST stay, with the reason beside the registration, on release.offline_pre_acceptance, studio.startup_workspace, gui.studio_missing_runtime, ux.usability_baseline, ux.studio2_first_song, test_dpi_scaling_ext, studio.mg4856_opening_is_safe, studio.startup_own_profile and the backlog.r8_285 tests.
- **FR-004**: No test, assertion, test size, time limit or run-alone setting may change.
- **FR-005**: governance.r8_serial_locks_b MUST fail when a registration outside the list of FR-003 holds the lock, and MUST name the test and the file. It MUST show with a planted case that it can fail.
- **FR-006**: Each changed test MUST pass five of five runs beside other tests on a busy machine with reruns off. One failure MUST put its lock back with the failure as its reason. That test then joins the list of FR-003, so the guard accepts it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every test that held the lock in gate 7 or on main at d42fac0dee is listed with a decision and a reason.
- **SC-002**: A comparison of all registrations before and after shows the lock as the only difference.
- **SC-003**: Every test that lost the lock passed five of five proof runs.
- **SC-004**: In the first gate with the change, window tests that wait only for each other add less than 120 s to the one-at-a-time part (gate 7: 1,175 s). The whole test time is reported beside it, without a claim, since it depends on what else runs.
- **SC-005**: In the first two gates with the change no changed test fails, not even one that passes on the rerun.

## Assumptions

- The estimate of 12 to 17 minutes less per gate is from gate 7's times, not from a run.
- A window test added after d42fac0dee follows FR-002; one that starts the real program or has no folders of its own joins the list of FR-003. The guard names each that is missed.
- The guard reads the usual form of a registration. The lock in a quoted name or set by set_property(TEST ...) passes it.
- The lead has the proof runs and gates run in a slot; this branch runs no build and no ctest suite.
- Out of scope: the 75 tests that run alone (MG-4181), and giving test_dpi_scaling_ext and ux_baseline folders of their own.
