# Feature Specification: MG-1197 RUN_SERIAL GUI and big serial tests to RESOURCE_LOCK

**Feature Branch**: `round8/mg-1197-serial-locks`

**Created**: 2026-12-10

**Status**: Draft

**Input**: Owner, PM session 19:40 EST: "get the tests rework and stripped down so the build is less than 20 or 25 minutes
again with testing". Gate-time plan step 6a (C:/GIT/MidiGenesis-tmp/gate-time-plan.md, build engineer review item 2).
Predecessors MG-1014 and MG-1087 (extended tier, branch round8/mg-1014-1087-tier).

## Background

A test marked RUN_SERIAL runs with nothing else beside it, so its whole duration adds to the gate's wall time. The
registered test list of this branch has 172 RUN_SERIAL tests. 93 of them are Qt/GUI tests whose only stated reason is
that they start offscreen studio windows ("serial like the other studio suites", "single transport", "activates the
window", "changes the application font"). The offscreen platform is per process, so these programs share no display.
What they do share across processes is:

- the settings store of the test runner application (the QSettings native store; HKCU registry on Windows), which the
  studio reads and writes when no settings file is given (keyboard map, motion preferences, window layout);
- the QStandardPaths test-mode folders that every QtTest program uses (tests/support/mg_test_main.h turns test mode on
  for all of them), where audits, transcripts and the key ring ledger of the studio go;
- the machine load of many window starts at once.

A shared named lock (RESOURCE_LOCK `qt-offscreen`) keeps these programs from running beside each other, exactly as
today, while letting the rest of the parallel suite run beside them.

## Clarifications

### Session 2026-12-10

- Q: Which tests form the neighbour set that runs beside the converted tests in the proof? → A: every registered test
  built from tests/gui (runner mg_studio_tests) that has neither RUN_SERIAL nor the qt-offscreen lock, run once with the
  converted tests in one `-j 24` call (lead default, autonomous run).
- Q: Which cost data gives the before/after serial wall? → A: the slot build's Testing/Temporary/CTestCostData.txt
  averages, the same file for before and after, with tests missing from it listed as "no cost data" (lead default).
- Q: What happens when a converted test fails in the 20-repetition run? → A: that test alone returns to RUN_SERIAL with
  the observed failure written as its reason; nothing is retried and no timeout is raised (lead default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - GUI tests no longer stop the whole suite (Priority: P1)

The lead runs a batch gate. The 93 studio-window tests run one at a time among themselves, but the non-GUI tests keep
running beside them, so the serial part of the test step shrinks by the time of those 93 tests.

**Why this priority**: it is the largest serial block outside the extended tier and the owner's 20-25 minute target
depends on it.

**Independent Test**: list the registered tests and their properties before and after; run the converted tests 20
times in a row with 24 parallel jobs through the test pool.

**Acceptance Scenarios**:

1. **Given** the registered test list before the change, **When** the list is taken after the change, **Then** the
   names are identical and the only property differences are, for the 93 listed tests, RUN_SERIAL removed and
   RESOURCE_LOCK `qt-offscreen` added.
2. **Given** the 93 converted tests, **When** they run with `--repeat until-fail:20 -j 24` through the test pool,
   **Then** every repetition passes.
3. **Given** the neighbour set (the tests/gui studio tests that already run in parallel without RUN_SERIAL), **When** it
   runs together with the converted tests with `-j 24`, **Then** all pass.

---

### User Story 2 - The three big serial tests carry a named reason (Priority: P2)

cli.r6_studio_client_cli_parity (about 245 s), cli.r6_operator_authored_replay (about 118 s) and
governance.r6_journal_kill_points_3 (about 170 s) are examined. Each gets a named RESOURCE_LOCK only where a shared
file, folder, port or registry key can be named; otherwise it stays RUN_SERIAL and the reason is written next to it.

**Why this priority**: they are the largest single serial items, but converting them without a named resource would
hide a real load problem.

**Independent Test**: read the CMake comment and this spec's decision table for each of the three tests.

**Acceptance Scenarios**:

1. **Given** a test that writes only below its own work folder and was made serial only for timeouts under load,
   **When** it is examined, **Then** it stays RUN_SERIAL with the written reason "no shared resource; serial for CPU
   contention" and is handed to MG-1200 (slowest tests) for splitting or lighter setup.
2. **Given** governance.r6_journal_kill_points_3, which times kills against the live process tree, **When** it is
   examined, **Then** it stays RUN_SERIAL (real process-tree kill timing, kept by the plan's rule) with that reason.

### Edge Cases

- Observed in the proof (2026-12-10): test_review_hub failed in both of the first two 5-repetition chunks beside the
  parallel suite (reachabilityByKeyboard: "page:history focus not in the action bar"). It was the 98th candidate and
  stays RUN_SERIAL with that reason in tests/round4_workspace.cmake. Its fix goes to MG-1198 or later.
- Observed in proof chunk 4: usability.task_success_smoke failed once (journey r4_local_detect timed out on its
  10000 ms bound waiting for the local model offer). A timing bound, so it stays RUN_SERIAL with that reason in
  tests/usability.cmake.
- Observed in proof chunk 4: test_responsive_layout_150 hung in foldAndUnfoldEachArea until its 300 s timeout
  (normally about 7 s). The same program runs at 100/150/200%, so all three registrations stay RUN_SERIAL with that
  reason in tests/shell.cmake. 93 tests are converted.

- A converted test that fails only when run beside the non-GUI suite: it goes back to RUN_SERIAL with the observed
  failure as its reason (recorded in the evidence file); it is not retried or given a longer timeout to pass.
- RESOURCE_LOCK entries that governance.temp_leak appends later (one per test it reruns) must still be present after the
  change: the lock is set before temp_leak's deferred append, so both locks hold.
- Tests with a timing or machine-wide reason (test_sandbox CPU/wall kills, test_fluidsynth_loader load bound, perf.*
  budgets, core.r8_reliability kill timing, Windows credential-store tests, workspace power-loss and kill tests,
  release.offline_pre_acceptance, which starts the real studio and observes its outbound connections) are not touched;
  they belong to MG-1198 and later.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The 93 tests listed in evidence/move1-tests.txt MUST drop RUN_SERIAL and take RESOURCE_LOCK `qt-offscreen`
  in one change.
- **FR-002**: Every CMake site changed MUST carry a comment with the reason (studio window programs share the runner's
  settings store and the Qt test-mode folders; the lock keeps them from running beside each other).
- **FR-003**: Test names, commands, labels, timeouts, environments and pass/fail expressions MUST stay unchanged; the
  registered list before and after MUST be identical.
- **FR-004**: No product source changes; Windows product outputs stay byte-identical.
- **FR-005**: cli.r6_studio_client_cli_parity, cli.r6_operator_authored_replay and governance.r6_journal_kill_points_3
  MUST each get either a named RESOURCE_LOCK for a named shared resource or stay RUN_SERIAL with a written reason in
  both this spec and the CMake comment.
- **FR-006**: The converted tests MUST pass 20 repetitions with 24 parallel jobs (`--repeat until-fail:20 -j 24`)
  through the test pool, and the neighbour set MUST pass with them.
- **FR-007**: `^(governance|docs)\.` and `build.tier*` MUST pass after the change.
- **FR-008**: The evidence file MUST record the serial test count and the serial wall time (sum of the CTestCostData
  average durations of the RUN_SERIAL tests) before and after.
- **FR-009**: Comments in test sources that state "RUN_SERIAL" for a converted test are updated to name the lock.

### Key Entities

- **Converted test**: one registered test whose RUN_SERIAL is replaced by RESOURCE_LOCK `qt-offscreen`.
- **Serial wall**: sum of the average durations (CTestCostData) of all RUN_SERIAL tests in the registered list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The RUN_SERIAL count of the registered list falls from 172 to 79 (exact figures in the evidence file).
- **SC-002**: The serial wall falls by the sum of the converted tests' averages (recorded before and after).
- **SC-003**: 20 of 20 repetitions of the converted tests pass with 24 parallel jobs; the neighbour set passes.
- **SC-004**: The registered test list is identical before and after (0 names added or lost).

## Decision table (move 2)

| Test | Shared resource found | Decision | Reason |
|---|---|---|---|
| cli.r6_studio_client_cli_parity | none: writes only below its own WORK folder (tests/r6/operator/client/client_parity.cmake) | stays RUN_SERIAL | heavy sequential multi-process run that timed out under gate load (gates CE, CF, INTEG2); CPU contention, not a shared file; MG-1200 splits it |
| cli.r6_operator_authored_replay | none: writes only below its own WORK folder (tests/r6/operator/driver/authored_replay.cmake) | stays RUN_SERIAL | same as above |
| governance.r6_journal_kill_points_3 | none: shards share no files (chore C31) | stays RUN_SERIAL | times each kill against the live process tree (taskkill /F /T at a journal point) and failed under parallel load (chore 2026-12-08); real process-tree kill timing stays serial (plan rule) |

## Assumptions

- The 93 tests were made serial only for the shared studio state named above; the 20-repetition run under 24 jobs is
  the proof that no further hidden resource exists.
- Non-GUI tests that run in parallel today do not use the runner settings store of mg_studio_tests or its test-mode
  folders (they run under other runner names).
- The gate runs `-j 24`; agents run the proof through the test token pool.
