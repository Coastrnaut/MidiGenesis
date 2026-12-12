# Feature Specification: Serial tests off the gate's serial chain

**Feature Branch**: `feat/mg-1204-serial-parallel`
**Created**: 2026-12-11
**Status**: Draft
**Input**: MG-1204 (owner request through the lead, 2026-12-11; build engineer's proposal): move the three remaining
RUN_SERIAL default-tier tests off the serial chain so a warm Windows gate takes 20-25 minutes.

## Background

After MG-1199/MG-1200 the warm gate is estimated at 28-32 minutes. About 9 minutes of it is a serial chain of three
tests that run alone while the rest of the suite waits: cli.r6_studio_client_cli_parity (~293 s at the gate),
cli.r6_operator_authored_replay (~213 s) and test_review_hub (~30 s, but it blocks all other tests while it runs).
MG-1200's ×20 proofs (specs/1200-…/evidence/repeat-20-serial.md) showed:

- The two CLI tests are sequential drivers that start one studio program at a time and share no file, folder, port or
  registry key with other tests. They ran beside 24 other test slots and passed several times, then hit their 900 s
  limit. The cause is CPU contention.
- test_review_hub, under the shared Qt window lock, failed once at shellSectionSurvivesRestart: a restart showed the
  "history" section. The test reads the section and stored value after a fixed five rounds of event processing.

## Clarifications

### Session 2026-12-11

- Q: Shard by what? → A: By case. Parity: case i (catalog examples in catalog order, then the five refusal cases)
  belongs to shard (i mod 4) + 1. Replay: unit u (the deduplicated songs in sorted order, then the three planted
  hazards) belongs to shard (u mod 4) + 1. Case folder names (e000…) and every assertion and message are unchanged.
- Q: Names? → A: Shard 1 keeps the old name; shards 2-4 are `cli.studio_client_cli_parity.shardK` and
  `cli.operator_authored_replay.shardK` (K = 2..4). The old-to-new map ships in the same commit
  (evidence/test-name-map.md). 2026-12-11 (lead): first drafted as `<old name>_2.._4`; renamed so the new names and
  their tests/test-audit.tsv rows carry no history wording (governance.no_round_wording ratchet, area `tests` stays at
  1402). The shards are recorded by the client feature file and registered from tests/operator_shards.cmake, so the
  audit row's registration site is outside tests/r6.
- Q: How much CPU does a shard reserve? → A: PROCESSORS 6 (build engineer), so at -j 24 the gate starts fewer
  neighbours beside a shard. COST is set to the shard's expected seconds, so the scheduler starts shards early.
- Q: What counts as proof? → A: `ctest --repeat until-fail:20 -j 24` on the eight shards and test_review_hub beside
  their neighbours (the qt-offscreen tests), with a build or gate running on the machine; plus one planted failure
  run in which every shard fails. A test that still fails stays serial, with the observed failure written as its reason.
- Q: Timeouts? → A: Unchanged (900 s per shard, 300 s for test_review_hub). No retries.
- Q: Which counts must add up across shards, given that the replay check counts every song file in each shard? → A:
  Summed and compared: parity cases, both_ran, refused_before_start, identical (and the list of product_nondeterministic
  cases, joined); replay scripts, calls_replayed, unrecorded, hazards_flagged. Replay's songs count (every song file,
  before deduplication) is the same in every shard and is reported, not summed. (Autonomous default, lead decision.)
- Q: What COST does a shard get? → A: Its expected seconds at the gate: one quarter of the unsharded gate time, rounded
  up (parity 80, replay 60). The value is corrected from the first two gate manifests. (Autonomous default.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The two CLI checks run as parallel shards (Priority: P1)

The gate runs the parity and replay checks as four shards each, beside the rest of the suite, instead of alone.

**Why this priority**: About 8.5 of the ~9 serial minutes.

**Independent Test**: Run the eight shards together; each prints its OK line. Their case counts add up to the old run's
counts.

**Acceptance Scenarios**:

1. **Given** the configured suite, **When** the test list is shown, **Then** it has cli.r6_studio_client_cli_parity
   and cli.studio_client_cli_parity.shard2..4, and cli.r6_operator_authored_replay and
   cli.operator_authored_replay.shard2..4. None is RUN_SERIAL. Each has PROCESSORS 6, a COST, and its
   own work folder and temporary folder.
2. **Given** the eight shards, **When** they run, **Then** every case runs in exactly one shard. The summed counts
   equal the unsharded counts (the counts named in Clarifications).
3. **Given** a planted failure in the first case of every shard, **When** the shards run, **Then** all eight fail.

---

### User Story 2 - The Review hub test runs under the shared Qt window lock (Priority: P2)

test_review_hub runs under the qt-offscreen lock, as the other window tests do, instead of alone.

**Why this priority**: It removes the last serial test of the chain. That test is short, but it holds up the whole suite while it runs.

**Independent Test**: test_review_hub passes 20 times in a row under the lock beside the other qt-offscreen tests.

**Acceptance Scenarios**:

1. **Given** a key press or a restart in shellSectionSurvivesRestart or simpleLevelHistoryByCtrl5, **When** the test
   checks the section, workspace or stored value, **Then** it waits for the expected value with a bounded retry
   (QTRY_COMPARE, 5 s default) instead of reading it once after a fixed number of event rounds.
2. **Given** the ×20 proof, **When** a run fails, **Then** test_review_hub stays RUN_SERIAL with the observed failure
   written as the reason.

---

### User Story 3 - Proof and record (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the changes, **When** `ctest --repeat until-fail:20 -j 24` runs the eight shards, test_review_hub and
   the qt-offscreen tests with a build or gate on the machine, **Then** every test passes 20 times. The log summary is
   in evidence/repeat-20.md.
2. **Given** the change, **Then** evidence/od-r8-15-rows.md has one row per changed or added test, and
   evidence/test-name-map.md maps every case to its shard.

### Edge Cases

- A shard with no case (more shards than cases): not possible here (both lists have more than 4 units). The shard
  still prints its OK line with zero counts.
- A shard killed by its timeout leaves its run folder behind. The next run uses a new run folder, as today.
- `-DSHARD` absent: the scripts run every case (1/1), so a manual run is unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The parity and replay checks MUST accept `-DSHARD=K/N` and run only their own cases (the case rule in
  Clarifications). Without it they MUST run every case.
- **FR-002**: Each check MUST be registered as 4 shards: the old name for shard 1, `cli.<check>.shard2..4` (no history wording) for the others. Each shard
  MUST have its own work folder and temporary folder, PROCESSORS 6, a COST and the old pass pattern, label and
  timeout, and MUST NOT be RUN_SERIAL.
- **FR-003**: Case ids, assertions and messages MUST be unchanged. The summed shard counts MUST equal the unsharded run.
- **FR-004**: test_review_hub's checks after a key press or a restart MUST wait for the expected value with
  QTRY_COMPARE. Its settle step MUST deliver posted events before processing events. It MUST use RESOURCE_LOCK
  qt-offscreen instead of RUN_SERIAL once the ×20 proof passes.
- **FR-005**: The proof MUST be `ctest --repeat until-fail:20 -j 24` with a build or gate running on the machine, plus a
  planted-failure run in which every shard fails. A test that fails MUST stay serial with the observed reason.
- **FR-006**: Files changed: tests/r6/operator/client, tests/r6/operator/driver, tests/gui/test_review_hub.cpp and
  tests/studio_pages.cmake (where test_review_hub's properties are set), tests/operator_shards.cmake and its include in
  tests/CMakeLists.txt (registration of shards 2..4), the generated tests/test-audit.tsv rows, plus this feature's
  specs folder.
- **FR-007**: No timeout, retry or product code change.

### Key Entities

- **Shard**: one CTest test running the cases with index mod 4 = K-1 of one check.
- **Old-to-new map**: case or unit index → test name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Zero RUN_SERIAL tests among the three after the change, or each remaining one has an observed failure as
  its reason.
- **SC-002**: The ×20 proof passes 20/20 for every changed test.
- **SC-003**: The summed shard counts equal the unsharded counts.
- **SC-004**: The gate's serial chain drops by about 8-9 minutes, measured from two gate manifests (CTestCostData)
  after merge.

## Assumptions

- The gate runs ctest at -j 24 (GATE_TEST_JOBS), and PROCESSORS counts against it.
- The 4-helper-process rule is met: each shard starts one studio program at a time.
- MG-1203 (governance.gate_time_budget) is a separate check and is not changed here.
