# Feature Specification: MG-1198 RUN_SERIAL parallel-safe part b (governance, evidence, r6 process, ledger_cpp, repo_check)

**Feature Branch**: `feat/mg-1198`

**Created**: 2026-12-11

**Status**: Draft

**Input**: Owner, PM session 2026-12-10 19:40 EST: "get the tests rework and stripped down so the build is less than 20 or
25 minutes again with testing". Gate-time plan step 6 part b (C:/GIT/MidiGenesis-tmp/gate-time-plan.md). Predecessors
MG-1014 and MG-1087 (extended tier); follows MG-1197 (part a, branch round8/mg-1197-serial-locks, which this branch
contains).

## Background

A test marked RUN_SERIAL runs with nothing else beside it, so its whole duration adds to the gate's wall time. After
MG-1197 the registered list has 79 RUN_SERIAL tests (76 in the default tier). Part b covers the ones registered from
tests/governance, tests/evidence, tests/r6/process, the ledger tests and the repo_check batches. Each was examined for
the reason it was made serial and whether that reason names a shared resource:

| Test | Why it was serial | Decision |
|---|---|---|
| governance.r6_multiplicity_registry, _unregistered_refused, _claim_families | the three parts write one shared evidence file (.autonomy/evidence/MG-709/multiplicity-selftest.json) | convert: named lock `mg709-multiplicity-evidence` held by the three only |
| governance.r6_multikey_redaction and test_credentials_multikey | both use the Windows credential store and once failed beside each other | convert: named lock `windows-credential-store` held by the two |
| governance.r6_premerge_freshness | a 10 s wall-clock budget measured 10.2 s under load | convert, no lock: the budget is now scaled by the measured machine load (chore C8) and the test writes only below its own scratch folder |
| evidence.r7_endpoint_poller | no reason written (added in MG-915) | convert, no lock: its children listen on ephemeral loopback ports and it watches only its own child process ids |
| release.offline_pre_acceptance (repo_check batch r6-282) | starts the real studio offscreen | convert: lock `qt-offscreen`, the same lock MG-1197 gave the other studio window programs (the studio reads the per-user settings store) |
| evidence.r6_fz01_freeze_tools, evidence.r7_run_entry | their verdict reads `git status` of the source tree; a parallel test that wrote into the source tree made it dirty | keep RUN_SERIAL: the writers into the source tree cannot be named as one lock; reason written next to each |

## Clarifications

### Session 2026-12-11

- Q: Which tests form the neighbour set in the proof? → A: every other default-tier test registered from tests/governance
  (by name prefix `governance.`) and tests/evidence (prefix `evidence.`) that has neither RUN_SERIAL nor any of the three
  locks, run once together with the converted tests in one `-j 24` call (lead default, autonomous run).
- Q: Which cost data gives the before/after serial wall? → A: this build's Testing/Temporary/CTestCostData.txt
  averages, the same file before and after; tests without cost data are listed as "no cost data" (lead default, as
  MG-1197).
- Q: What happens when a converted test fails in the 20-repetition run? → A: that test alone returns to RUN_SERIAL with
  the observed failure as its written reason; nothing is retried and no timeout is raised (lead default, as MG-1197).
- Q: Where does governance.r8_serial_locks_b get the registered listing it checks? → A: at test time it runs
  `ctest --show-only=json-v1` on the build tree it is registered in (the same configuration), so it checks exactly what
  that build would run (lead default, autonomous run).
- Q: Where is the list of converted tests and their expected locks kept? → A: in one plain table inside the check
  script itself (test name, lock or "none"), next to the planted listing; the check is a default-tier governance test
  (lead default, autonomous run).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Governance and evidence tests no longer stop the whole suite (Priority: P1)

The lead runs a batch gate. The converted tests run beside the rest of the suite; tests that share a named resource
still never run beside each other.

**Why this priority**: it removes the converted tests' time from the serial chain of every gate.

**Independent Test**: list the registered tests and their properties before and after; run the converted tests 20
times with 24 parallel jobs through the test pool, then once with the neighbour set.

**Acceptance Scenarios**:

1. **Given** the registered test list before the change, **When** the list is taken after it, **Then** the names are
   identical and the only property differences are, for the converted tests, RUN_SERIAL removed and the decision-table
   lock added (or no lock where the table says so).
2. **Given** the converted tests, **When** they run with `--repeat until-fail:20 -j 24` through the test pool, **Then**
   every repetition passes.
3. **Given** the neighbour set, **When** it runs with the converted tests at `-j 24`, **Then** all pass.

---

### User Story 2 - A missing lock is caught (Priority: P2)

A later change drops a lock from a converted test (for example the shared evidence-file lock of the three multiplicity
parts). A governance check fails and names the test and the missing lock, so a shared-file collision cannot come back
silently.

**Why this priority**: the lock is the only thing that keeps the resource safe after RUN_SERIAL is gone.

**Independent Test**: run the check on the real listing (passes) and on a planted listing with the multiplicity lock
removed (fails).

**Acceptance Scenarios**:

1. **Given** the real registered listing, **When** governance.r8_serial_locks_b runs, **Then** it reports OK.
2. **Given** a planted listing where one multiplicity part lacks `mg709-multiplicity-evidence`, **When** the check runs on
   it, **Then** it fails naming that test and lock.
3. **Given** a planted listing where a converted test is RUN_SERIAL again with no written reason, **When** the check
   runs, **Then** it still passes (going back to serial is always allowed; only a missing lock on a non-serial converted
   test fails).

---

### User Story 3 - Kept-serial tests carry a written reason (Priority: P3)

evidence.r6_fz01_freeze_tools and evidence.r7_run_entry stay RUN_SERIAL with the reason written next to each.

**Independent Test**: read the CMake comment at each site and the decision table above.

**Acceptance Scenarios**:

1. **Given** either test, **When** its registration is read, **Then** the comment states that its verdict reads the
   source tree's git status and that the writers cannot be named as one lock.

### Edge Cases

- A converted test that fails only beside the parallel suite goes back to RUN_SERIAL with the observed failure as its
  reason, recorded in evidence/proof.md; it is not retried or given a longer timeout.
- RESOURCE_LOCK entries that governance.temp_leak appends later (one per test it re-runs) still hold: the decision-table
  lock is set first and temp_leak appends to the list.
- test_credentials_multikey is registered from tests/qt (part a's folder) but its serial property is set in
  tests/ai/multikey/multikey.cmake beside governance.r6_multikey_redaction; it changes there, in the same line.
- Tests in tests/cli (cli.r6_* small serial tests), governance.r6_journal_kill_points_3 (MG-1200, kill timing),
  research.r7_runner_slim (extended tier) and tests/governance/temp_leak.cmake (MG-1199) are not touched.
- The ledger tests (tests/ledger_cpp, already one shared RESOURCE_LOCK since 2026-12-08) and the other repo_check batches
  have no RUN_SERIAL test left; nothing changes there.
- A converted test missing from a build (Qt, Python or platform guard off) is skipped by the check (FR-011).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The nine tests marked "convert" in the decision table (five registration sites: the multiplicity loop, the
  credential-store line, premerge_freshness, endpoint_poller and offline_pre_acceptance) MUST drop RUN_SERIAL and take
  the lock named there (none for governance.r6_premerge_freshness and evidence.r7_endpoint_poller).
- **FR-002**: Every changed registration MUST carry a comment with the reason it was serial and the resource now locked
  (or why none is needed).
- **FR-003**: Test names, commands, labels, timeouts, environments, fixtures and pass/fail expressions MUST stay
  unchanged; the registered list before and after MUST be identical by name, apart from the one added check
  governance.r8_serial_locks_b (FR-007).
- **FR-004**: No product source changes; Windows product outputs stay byte-identical.
- **FR-005**: evidence.r6_fz01_freeze_tools and evidence.r7_run_entry MUST stay RUN_SERIAL with the written reason of
  User Story 3.
- **FR-006**: The proof MUST run the converted tests with `--repeat until-fail:20 -j 24` and once with the neighbour set
  through the test pool, and record the results in evidence/proof.md.
- **FR-007**: A new default-tier governance check, governance.r8_serial_locks_b, MUST read the registered listing of
  its own build tree at test time (`ctest --show-only=json-v1`), compare it with its own table of converted tests and
  expected locks, and fail, naming the
  test and the lock, when a converted test is neither RUN_SERIAL nor holding its decision-table lock; it MUST also run a
  planted listing with the multiplicity lock removed and require that to fail.
- **FR-010**: governance.r8_serial_locks_b MUST get the bookkeeping every new governance test needs (its row in
  tests/governance/dispositions.json and any census or family row the governance checks require), so the existing
  governance checks stay green.
- **FR-011**: A converted test that the build does not register (its Qt, Python or platform guard is off) MUST be
  reported as skipped by the check, not as a failure; the check fails if the real listing has none of the converted
  tests at all.
- **FR-008**: The serial count and serial wall (CTestCostData averages, all registered and default tier) MUST be recorded
  before and after in evidence/serial-before.txt and evidence/serial-after.txt.
- **FR-009**: A converted test that fails in the proof MUST go back to RUN_SERIAL with the observed failure as its reason.

### Key Entities

- **Converted test**: a registered test that lost RUN_SERIAL; has a reason and a lock (or "no lock" with a reason).
- **Lock**: a named shared resource (`mg709-multiplicity-evidence`, `windows-credential-store`, `qt-offscreen`).
- **Listing**: the `ctest --show-only=json-v1` output of a configured build.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The default-tier serial count drops by the number of converted tests (up to 9) and the serial wall by their
  summed cost-data averages, recorded before and after.
- **SC-002**: 20 of 20 repetitions of the converted tests pass at 24 parallel jobs; the neighbour run passes 100%.
- **SC-003**: The registered test names before and after are identical apart from governance.r8_serial_locks_b
  (1 added, 0 removed).
- **SC-004**: The planted missing-lock listing fails the check 100% of the time; the real listing passes.

## Assumptions

- The qt-offscreen lock and its meaning come from MG-1197 (this branch contains it).
- The proof runs on a slot-style Ninja Release build under paid-run load; cost-data sums are estimates, not a measured
  gate (MG-1009 measures gates).
- Savings are small (about 1-2 min of serial wall); the larger serial items (fz01, run_entry, kill_points_3) stay serial
  for stated reasons and are later work (MG-1200 or a follow-up id).
