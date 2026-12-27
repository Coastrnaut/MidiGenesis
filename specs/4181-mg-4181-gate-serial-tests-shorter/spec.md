# Feature Specification: The gate's one-at-a-time tests take less time, with every check kept

**Feature Branch**: `fix/mg-4181`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-4181: for each test the gate runs one at a time, record why. Tests that only share files get their own folder or a lock with the tests they really collide with. Long tests with one timing part are split so that only that part stays one at a time. The benchmark tests stay. No test, assertion, size or limit is dropped or weakened."

## Clarifications

### Session 2026-12-22

Settled with defaults under the owner's standing rule to work autonomously; each can be reversed.

- Q: What is a "busy machine" in the proof runs? → A: 24 test places are in use for the whole run, as in the gate, made by three runs of 8 side by side; the run's start and end time and what else ran are written down.
- Q: Which tests are the neighbours? → A: every parallel test of the same areas (core experiment, evidence, workspace, storage and crash tests), and the changed tests themselves, in the same call.
- Q: What counts as a failure? → A: any failure of a changed test, also one that ends at a time limit or passes on a rerun. Reruns are off in the proof runs.
- Q: May a changed test become serial again later without a new feature? → A: yes; if it fails beside others in a gate, the lead puts it back with the failure as the reason.

## User Scenarios & Testing *(mandatory)*

**Words used**: a *serial* test runs alone: the gate starts no other test beside it. A *parallel* test may run beside others.
The *serial part* of a gate is the summed time of its serial tests. A *lock* keeps only the named tests apart.

### User Story 1 - Tests whose reason has gone run beside other tests (Priority: P1)

The build lead waits for each gate. Three of its longest serial tests run alone for a reason that was fixed later:

| Test | Written reason | What changed since |
|---|---|---|
| core.experiment_receipts | failed twice beside other tests: the second search's MIDI hashes differed from the first's (gate 1220j, 2026-12-20) | Cause: a 60 s search budget cut the first search short on a busy machine. Commit 72a288fd49 (2026-12-21) gives both searches 400 s and the test says so when one is cut. The serial setting (3a2356e849) is older than that fix. |
| evidence.r7_run_entry | another test wrote into the source tree while git status was read (1b7dc3fdc1, 2026-12-08) | Commit 3d549f6a99 (2026-12-09): git status is read only in a planted folder that is its own repository, never in the source tree. |
| evidence.r6_fz01_freeze_tools | its check-only verdict reads git status of the source tree | The assertion needs a verdict to be printed and accepts either outcome, so another test's file cannot fail it. Every other check uses planted folders. |

**Why this priority**: together 202 s of the 937 s serial part in the gate of 2026-12-22 18:10 EST, and 446 s of 1,858 s in the
busier 13:00 EST gate. No test code changes.

**Independent Test**: run the three tests five times beside their neighbours on a busy machine.

**Acceptance Scenarios**:

1. **Given** a busy machine and the neighbour tests running, **When** the three tests run five times, **Then** each passes all five times without a rerun.
2. **Given** one of them fails once in those runs, **When** the result is recorded, **Then** that test is serial again with the observed failure as its reason.

---

### User Story 2 - Crash and storage tests that share nothing run beside other tests (Priority: P2)

Twelve crash, storage and import tests of 1.6 s or more have no written reason. Each works in its own temporary folder, starts and
stops only its own helper processes and judges no time: test_crash_before_dispatch, test_crash_after_dispatch,
test_crash_after_candidate, test_crash_during_approval, test_crash_during_manual_edit, test_fault_edit_race,
test_fault_disk_access, test_workspace_powerloss, backlog.r8_172.ac01, backlog.r8_173.ac01, test_workspace_migration and test_workspace_persistence_e2e.

**Why this priority**: about 127 s of the 937 s; the crash tests start many processes and slow down most under load.

**Independent Test**: as Story 1, with the fault recovery tally read afterwards.

**Acceptance Scenarios**:

1. **Given** a busy machine and the neighbour tests running, **When** the twelve tests run five times, **Then** each passes all five times without a rerun.
2. **Given** the five crash tests ran beside each other, **When** the fault recovery tally is read, **Then** it finds the record of each and its totals are those of a serial run.

---

### User Story 3 - Everyone can see why a test runs alone (Priority: P3)

The lead reads one list with each serial test of the gate, its reason and what was done.

**Why this priority**: it saves no time itself, but the next person need not study the 70 tests again.

**Independent Test**: compare the list with the serial tests of the gate's own test listing.

**Acceptance Scenarios**:

1. **Given** the listing of the gate of fb5dd0b012, **When** it is compared with the list, **Then** all 70 serial tests are in it, each with a reason and a decision.

### Edge Cases

- A changed test fails once in the proof runs: it goes back to serial. It is not retried, and its limit is not raised.
- The locked experiment family (coverage, receipts, arm, runner fixes, scaffold) runs one after another; with receipts it takes about 470 s, less than the parallel part of a gate (about 17 min), so it does not lengthen the gate.
- A test goes back to serial: SC-004 is measured with the tests that are left, and the report names the test and the lost time. If the saving is then under 30%, the lead decides whether to accept it; no further test is changed to reach the number.
- An unchanged neighbour fails in the proof runs: it is reported to the lead with its output. It counts against a changed test only if the two share something.
- Linux and macOS CI use the same settings. A changed test that fails there beside others goes back to serial on all platforms.
- A build without Qt or Python registers fewer tests; the settings of the tests it lacks are not needed there.
- A quiet machine: the saving is smaller, because serial tests are up to four times faster there.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The list MUST name each of the 70 serial tests of the gate of fb5dd0b012 with its time, its reason and its decision.
- **FR-002**: The three tests of Story 1 MUST run in parallel. core.experiment_receipts MUST keep its lock with the experiment family.
- **FR-003**: The twelve tests of Story 2 MUST run in parallel.
- **FR-004**: usability.task_success_smoke MUST stay serial and whole. Splitting off its one journey that failed (r4_local_detect, 1 of 20 runs on 2026-12-10) would not help: other journeys have waits of 2 to 15 seconds of the same kind.
- **FR-005**: Tests that judge a time or measure one MUST stay serial, among them cli.r6_bench_smoke, ux.usability_baseline, gui.zoom_frame_budget and the million-notes test.
- **FR-006**: cli.experiment_atomic_bundles and cli.morph_score_deep MUST stay serial in this feature. The first depends on the product's 90 s limit for each choice, the second asserts that up to 200 settings finish within the default 300 s.
- **FR-007**: No test, assertion, test size or time limit may be removed or changed; a comparison of the changed files before and after MUST show it.
- **FR-008**: Each changed test MUST pass five times in a row beside its neighbours on a busy machine (both as defined in Clarifications), with reruns off. One failure MUST put it back to serial with the failure as its reason.
- **FR-009**: The reason written next to each changed test MUST say why it may run beside others. A reason that no longer holds MUST be removed.
- **FR-010**: This feature MUST replace FR-005 of MG-1198 (the two evidence tests stay serial), because the behaviour behind it was fixed on 2026-12-09; the MG-1198 folder itself stays unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 70 serial tests are listed with a reason and a decision.
- **SC-002**: The source of every changed test is the same before and after; only how it is scheduled differs.
- **SC-003**: Every changed test passes five of five runs beside its neighbours on a busy machine.
- **SC-004**: The serial part of the gate falls by at least 30% against the same tests' own times in the same gate (serial part with the change, against serial part plus the changed tests' times). The minutes of two gates, before and after, are reported beside it.
- **SC-005**: The first two gates with the change show no failure of a changed test, not even one that passes on the rerun.

## Assumptions

- Gate times depend on what else runs, so two gates cannot be compared directly; SC-004 therefore uses the times within one gate.
- The proof runs happen in a build slot the lead assigns; their results are written in evidence/proof.md. The results of the gates come after the gated commit, so they go into amendments/001.md, named in the ledger notes.
- Serial tests under 1 s without a written reason (about 9 s together) stay as they are: the gain is too small for the risk.
- The responsive layout tests stay serial: one hung for 300 s beside others (2026-12-10) and the cause is not known.
- No long test has a timing part that can be split off here: the two longest need the time limit for nearly all their work, and the task smoke has waits in most journeys.
- A later feature may make cli.experiment_atomic_bundles parallel once the time of each choice under load is measured.
- No privacy, network or provider behaviour changes.
