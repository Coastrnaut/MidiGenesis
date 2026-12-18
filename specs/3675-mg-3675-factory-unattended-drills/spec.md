# Feature Specification: Song factory unattended-readiness safeguards and fault drills (MG-3675)

**Feature Branch**: `feat/mg-3675-factory-safeguards`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Codex R9-13 (facts 4-8 of eng-r9-p1): the song factory's batch runner (MG-3656, MG-3668, MG-3669) must be
safe to leave alone before any unattended run with more than one song. Close six gaps (two owners after a stale claim,
consent without age or version checks, no usage settlement after a send, recovery that rewrites an attempt record, an
uncertain result counted as failed in the per-song record, no wait for quiet windows) and prove each with a fault
drill on dev fixtures with the fake claude and the scripted mock. Amends MG-3656 (R9-3) and MG-3669 (the claim fix).

## Clarifications

### Session 2026-12-17

- Q: Which program's hash does consent pin as the binary? → A: The running factory program's own executable file (sha256), `midigenesis_ws` or `midigenesis`.
- Q: Which CLI version is compared with the consent at send time? → A: The version the route reports in its identity for that send; the arm's pinned version when the route reports none.
- Q: Does a quiet-window wait have a time limit? → A: No; it waits while QUIET or gate.lock exists, and STOP or PAUSE ends it.
- Q: What happens to calls already running when a runner is superseded? → A: They finish and record; no new send starts; the run ends `stopped` with `factory.runner_superseded` (exit 5).
- Q: How is a usage reading judged fresh when sends run in parallel? → A: By a per-send sequence number, not wall time: a reading records how many sends had started when it was taken, and it allows a start only when no send has started since (lead ruling relayed from slot-3).
- Owner decision 218 (relayed by the lead, 2026-12-17): the Claude Code `/usage` text is the audit source for usage
  readings; a reading taken from it is recorded with `source: cli-usage-text` and marked `undocumented` (the text is not a
  documented interface). A stale or missing reading never authorizes a send: each is a refusal with a named code
  (`factory.usage_unknown`, `factory.usage_stale`, `factory.usage_unsettled`), tested by the drills.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Exactly one runner owns a run (Priority: P1)

A person starts a detached batch and, by accident or after a crash, a second runner starts on the same run folder. The
person needs exactly one runner to send songs, and the other to stop without sending anything.

**Why this priority**: two owners can send the same cell twice and spend usage twice; it is the most expensive fault.

**Independent Test**: plant a stale claim and race two runners for it; plant a lock taken over under a running runner.

**Acceptance Scenarios**:

1. **Given** a run folder with a stale claim left by a crashed runner, **When** two runners race for it, **Then**
   exactly one holds the lock and the other refuses with `factory.runner_busy` and sends nothing.
2. **Given** runner A holds the lock with epoch 4, **When** runner B takes the lock over (epoch 5), **Then** A refuses
   its next send, heartbeat and lock cleanup with `factory.runner_superseded`, leaves B's lock in place and stops.

---

### User Story 2 - Consent and inputs still match before every send (Priority: P1)

The person approved one exact plan. Before every send the runner checks that the approval still covers what is sent.

**Why this priority**: an old or mismatched approval must never authorize spending.

**Independent Test**: plant consent with an old time, another CLI version, another plan or another runner binary.

**Acceptance Scenarios**:

1. **Given** consent older than the age limit (default 24 hours), **When** a send would start, **Then** the run pauses
   with `consent.stale` before the send and names the reason (`age`).
2. **Given** consent recorded for CLI version X, **When** the route reports version Y, **Then** `consent.stale`
   (`cli_version`), nothing sent.
3. **Given** consent for plan P, **When** the arm, pool, sheet or guide changes (any of them changes the pinned plan),
   **Then** the run refuses with `factory.mixed` before any send, as before; a consent file whose plan sha no longer
   matches run.json gives `consent.stale` (`plan`).
4. **Given** consent recorded with runner binary hash H, **When** a different runner binary runs the batch, **Then**
   `consent.stale` (`binary`), nothing sent.

---

### User Story 3 - Usage is settled after every send (Priority: P1)

After each subscription send the runner reads usage again and records it on the attempt's budget receipt.

**Why this priority**: an unattended run must not keep spending when it cannot see what it spent.

**Independent Test**: a usage source that fails or gives nothing after a send.

**Acceptance Scenarios**:

1. **Given** a usage source that answers after the send, **When** the send ends, **Then** the attempt's budget receipt
   holds `usage_after` and `settled: true`.
2. **Given** the after-send reading is missing or fails, **When** the send ends, **Then** the receipt holds
   `settled: false` and the run pauses with `factory.usage_unsettled`; no further send starts.

---

### User Story 4 - A kill during a send is recovered without rewriting history (Priority: P1)

**Independent Test**: plant an attempt left `sending` and restart the runner.

**Acceptance Scenarios**:

1. **Given** an attempt left `sending` by a killed runner, **When** a runner starts, **Then** the attempt's
   `record.json` is byte-identical, a new `recovery.json` beside it records `uncertain` (`factory.runner_gone`, time,
   new runner, epoch), an event is logged, the cell is shown `uncertain` and in the needs-a-person list, and it is
   never resent without `factory rerun`.
2. **Given** a per-song record (MG-3659) whose result event says `uncertain`, **When** it is read, **Then** the song's
   state is `uncertain`, not `failed`.

---

### User Story 5 - Quiet windows hold every send (Priority: P2)

**Independent Test**: plant `QUIET` or `gate.lock` in the configured build-token folder.

**Acceptance Scenarios**:

1. **Given** `QUIET` exists or `gate.lock` is held in the configured folder, **When** a send would start, **Then** no
   send starts until both are gone; `events.log` gets a `quiet_wait` line when the wait starts and a `quiet_end` line
   when it ends, each naming the time in US Eastern time; `STOP` and `PAUSE` still end the wait.
2. **Given** no folder is configured, **Then** the runner does not wait (no change).

---

### User Story 6 - Fault drills (Priority: P1)

Each drill runs on dev fixtures with the fake claude (by absolute path) or the mock route: ownership race, superseded
runner, stale consent (age, version, plan, binary), changed inputs, failed settlement, uncertain restart, kill after the
reply before the record is final, disk full (a write seam), malformed reply, fake usage limit, fake refusal, and the
Windows job-object start window (a hung call whose child starts at once still ends with its whole tree), and a
usage reader answering in the same second as a parallel send (no `factory.usage_stale`).

### Edge Cases

- A lock without an epoch (written before this feature) counts as epoch 0.
- Consent written before this feature has no binary hash or age: it is stale (`binary`), so the person consents again.
- A reply is saved but the runner dies before the final record write: the restart marks the attempt uncertain
  (recovery.json) and keeps the saved reply for the person; nothing is resent.
- A write fails (disk full): the attempt is not sent when the first record cannot be written; when the final write
  fails the run stops (`io` code) and the restart recovers the attempt as uncertain.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (MG-3669 claim fix): A stale claim is taken by an atomic rename to a name unique to the runner; only the
  runner whose rename succeeds may create the claim. After writing `runner.lock` the runner reads it back and proceeds
  only when it holds its own process number and epoch; otherwise `factory.runner_busy`, nothing sent.
- **FR-002**: Each lock take writes `epoch` = previous epoch + 1 (0 when none) in `runner.lock` and in `runner_start`
  and `takeover` events. Before each send, each heartbeat and the final lock removal the runner checks that the lock
  still holds its process number and epoch; if not it stops with `factory.runner_superseded`, never removes or rewrites
  the lock, and sends nothing more.
- **FR-003**: `factory consent` records `cli_version` (the arm's), `binary_sha256` (the running program) and
  `accepted_at`. Before each CLI send the runner refuses with `consent.stale` and a reason (`plan`, `cli_version`,
  `age`, `binary`) when the consent's plan sha differs from run.json, its CLI version differs from the version the
  route reports, it is older than the age limit (default 86400 s, `--consent-max-age-hours 1..168`), or its binary hash
  differs from the running program's. The run pauses (exit 4) and the attention list names `factory consent`.
  A changed arm, pool, sheet or guide changes the pinned plan and is refused before any send with `factory.mixed` (MG-3656
  FR-001), so it never reaches the consent check; the binary hash is the one input outside the plan.
- **FR-004**: After each subscription send the runner asks the usage source for an after-send reading. The attempt's
  `budget` gains `usage_after` (or null) and `settled` (true only with a valid reading). An unsettled receipt pauses the
  run (`factory.usage_unsettled`) before the next start. The typed-in reading never settles (it is not valid after a
  send), so a typed-in run pauses after each send as before, now with `factory.usage_unsettled`.
- **FR-005**: Recovery of an attempt left `sending` writes `cells/NNN/attempt-K/recovery.json` (`mg.factory.recovery/1`:
  state `uncertain`, code `factory.runner_gone`, time, runner pid, epoch, next action) and an `uncertain` event, and
  never rewrites `record.json`. Status, watch, attention and status.tsv read the recovery as the attempt's outcome.
- **FR-006**: MG-3659's per-song record maps a result event with outcome `uncertain` to state `uncertain` (other non-ok
  outcomes stay `failed`).
- **FR-007**: With a build-token folder configured (`--quiet-dir DIR` or `MG_BUILD_TOKEN_DIR`), no send starts while
  `DIR/QUIET` or `DIR/gate.lock` exists; the runner polls (default 30 s, test seam), logs `quiet_wait` and `quiet_end`
  events with the US Eastern time (`YYYY-MM-DD HH:MM EST`), and STOP or PAUSE ends the wait as usual.
- **FR-008**: A write seam (test only) makes the Nth record write fail; drills prove: first write fails → nothing sent;
  final write fails → run stopped and the restart leaves the attempt uncertain.
- **FR-010** (slot-3 finding): A usage reading is fresh only when it is under 10 minutes old and no send has started
  since it was taken, judged by a per-send sequence number (`sends_seen`, the number of sends started in the run
  folder when the reading was taken), never by whole-second wall times. A reader answering in the same second as a
  parallel send no longer pauses the run with `factory.usage_stale`; a reading taken before a send started never
  allows another start.
  The budget receipt records the reading's source; a `cli-usage-text` reading is recorded with `source_documented: false`
  (owner decision 218). A stale or missing reading is always a named refusal, never a send.
- **FR-009**: Drills (User Story 6) are automated tests using only the fake claude by absolute path and the mock route:
  zero real calls, zero outbound connections. mg_core stays Qt-free.

### Key Entities

- **runner.lock**: pid, start_time, host, started_at, heartbeat_at, epoch.
- **consent.json**: plan_sha256, cli_version, binary_sha256, accepted_at.
- **recovery.json** (`mg.factory.recovery/1`): state, code, recovered_at, runner pid, epoch, next_action.
- **Budget receipt** (attempt `budget`): receipt_id, usage_before, usage_source, usage_after, settled.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 20 planted stale-claim races, exactly one runner owns the run every time and the loser sends 0 times.
- **SC-002**: A superseded runner starts 0 further sends and leaves the new owner's lock byte-identical.
- **SC-003**: Each of the four stale-consent reasons starts 0 sends and names its reason.
- **SC-004**: A failed or missing after-send reading starts 0 further sends and leaves `settled: false` on the receipt.
- **SC-005**: After a planted kill during a send, the attempt record is byte-identical, the cell is uncertain and is
  sent 0 times again.
- **SC-006**: With QUIET or gate.lock present, 0 sends start; both log lines name an Eastern time.
- **SC-007**: Every drill of User Story 6 passes on dev fixtures with 0 real calls.

## Assumptions

- The build-token folder is configured explicitly; the product never guesses a repository layout.
- The age limit default (24 h) matches a working day of unattended runs; the person can shorten it.
- The job-object start window (a helper started in the instant before the job assignment) remains a known limitation;
  the drill shows that the call's own child tree still ends.
- Dependencies: MG-3656, MG-3662 (automatic usage reader as the after-send source), MG-3669.
