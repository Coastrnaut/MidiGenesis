# Feature Specification: MG-337 Durability policy

**Feature Branch**: `worktree-agent-a1c82768e324ac8e8` (spec directory `337-mg-337-durability-policy`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-337 Durability policy: Enable local SQLite WAL with synchronous FULL, verified pragma results and safe fallback/refusal. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Record effective modes; critical writes never report saved before commit. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: ADR R3-0001 (docs/round3/adr/0001-workspace.md, "Durability and backup"); autocreator.md section 5
"Commit protocol and recovery" items 4 and 5; MG-323 adapter (already sets journal_mode=WAL, synchronous=FULL,
foreign_keys=ON and refuses a mismatch); MG-324 writer queue.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: Where and when is the durability record written? → A: As a `durability.verified` row in the existing events
  table, in its own committed transaction immediately after migrations and before the store is returned; a failure to
  write it fails the open (no unrecorded writable session). Amended after convergence (2026-11-30): a row is appended
  only when the effective modes differ from the latest recorded row (or none exists), so every writable session is
  covered by a record of its exact modes without each open taking the write lock (per-open writes starved concurrent
  reader opens behind the single writer in `test_workspace_writer`).
- Q: Who owns the save status and what drives it? → A: A Qt-free save-status tracker in the core workspace module;
  only a successful commit result (revision token) moves it to saved; any failed mutation moves it to failed (sticky);
  reads never change it.
- Q: What counts as a network location? → A: A UNC path (starting with two slashes or backslashes, including
  `\\?\UNC\`); mapped network drive letters are not detected in this feature and are documented as a limit.
- Q: What do read-only opens verify? → A: They report the effective modes (and refuse nothing extra) because they never
  write; the existing MG-323 read-only rules stay.
- Q: How is "never saved before commit" demonstrated? → A: The adapter offers a test-only statement observer invoked
  before each statement of a write transaction; the test asserts the tracker is still "saving" when the final commit
  statement is reached, and a fault injected at that statement leaves the tracker "failed" and the file unchanged as
  seen by a second connection.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Saving is only claimed after it really happened (Priority: P1)

A musician makes an edit or accepts a change. The workspace shows "saving" while the change is being written and
switches to "saved" only once the change is permanently committed. If the write fails, the workspace says so, keeps
saying so until the problem is resolved, and tells the musician what is safe and what is not saved.

**Why this priority**: A false "saved" is the most damaging durability defect: the musician closes the app trusting
work that is gone.

**Independent Test**: Drive a commit while observing the save indicator at the moment the commit is finalised; inject a
failure at the final commit step and check the indicator never showed "saved" and stays "failed".

**Acceptance Scenarios**:

1. **Given** a pending change, **When** the change is being committed, **Then** the status is "saving" until the commit
   has completed, and "saved" (naming the committed version) only afterwards.
2. **Given** a commit that fails at its final step, **When** the failure is reported, **Then** the status is "failed",
   names the error, states that the last saved version is still intact, and does not return to "saved" until a later
   commit succeeds.
3. **Given** a failed critical save, **When** another part of the app asks whether billable provider work may start,
   **Then** the answer is no until a later save succeeds.

---

### User Story 2 - Durable settings are verified and recorded (Priority: P1)

Each time a workspace is opened for writing, the effective journal mode, synchronous level, foreign-key enforcement and
engine version are read back (not assumed) and recorded in the workspace's own history, so the musician and support can
see which durability mode was actually in force for every working period.

**Why this priority**: The acceptance gate is "record effective modes"; durability that is not verified is a guess.

**Independent Test**: Open a workspace file for writing, read the recorded durability event and compare it with an
independent reader's view of the file.

**Acceptance Scenarios**:

1. **Given** a workspace on a local disk, **When** it is opened for writing, **Then** a durability record states
   write-ahead logging, full synchronous commits, foreign keys on and the engine version, matching what an independent
   reader reports.
2. **Given** a read-only open, **When** the workspace is opened, **Then** the effective modes are reported to the caller
   but nothing is written.

---

### User Story 3 - Unsafe storage is refused, with an explicit safe fallback (Priority: P2)

If the storage location cannot provide write-ahead logging (for example a location without shared memory support or a
special in-memory target), the workspace is refused for writing with a clear explanation. Only if the caller explicitly
chooses the slower rollback-journal mode is the workspace opened in that mode, which still uses full synchronous
commits, is verified the same way and is recorded as a fallback. Network locations are flagged with a warning.

**Why this priority**: Prevents silently running with weaker durability; the fallback keeps the song accessible
without hiding the change.

**Independent Test**: Open a target where write-ahead logging cannot be enabled: refused by default; with the explicit
fallback choice, opened in verified rollback mode and recorded as such; a target that fails even that is refused.

**Acceptance Scenarios**:

1. **Given** a target where write-ahead logging cannot be enabled, **When** opened for writing without the fallback
   choice, **Then** the open is refused with a durability error naming the effective mode.
2. **Given** the same target and the explicit fallback choice, **When** opened, **Then** the rollback journal with full
   synchronous commits is verified and recorded as "fallback", never presented as the normal mode.
3. **Given** any target whose synchronous level reads back below full, **When** opened for writing, **Then** the open
   is refused regardless of the fallback choice.
4. **Given** a network path, **When** opened, **Then** the durability report carries a network-location warning.

### Edge Cases

- Engine silently ignores a setting (reads back a different value): refusal with the effective value in the message.
- Read-only open of a database not in WAL: allowed (no writes); report shows the effective mode.
- Disk full, permission denied or I/O error during the final commit: typed error, status "failed", nothing visible.
- A successful commit after a failure clears the sticky failure only when it is a real commit, not a read.
- Concurrent readers never see a change before its commit (existing MG-323 snapshot behaviour preserved).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A writable open MUST request write-ahead logging, full synchronous commits and foreign-key enforcement
  outside any transaction and MUST read each effective value back before any other write.
- **FR-002**: The durability policy MUST classify the effective values as: durable (WAL, synchronous FULL or stronger,
  foreign keys on), fallback (rollback journal DELETE with synchronous FULL or stronger and foreign keys on, only when
  the caller explicitly chose the fallback), read-only (any mode, for read-only opens, which never write) or refused
  (anything else). A refused writable open MUST fail and name the effective values: `ws.store.durability` for an
  unusable journal mode, `ws.store.pragma` for synchronous below FULL or foreign keys off (FR-010).
- **FR-003**: Every successful writable open MUST ensure that the latest durability event of the workspace records
  exactly its effective engine version, journal mode, synchronous level, foreign-key state, classification and
  warnings: when no event exists or the latest differs, it MUST append one in its own committed transaction before
  the store is handed to callers; when the latest is identical it MUST NOT take the write lock.
- **FR-004**: The adapter MUST expose the current durability report (effective values, classification, warnings) to
  callers, for read-only opens as well (read-only opens write nothing).
- **FR-005**: A path that names a network location (a UNC path) MUST produce a `network_location` warning in the report and the
  durability event.
- **FR-006**: A save-status tracker MUST distinguish clean, pending, saving, saved (with the committed revision token)
  and failed (sticky, with error code and message) and MUST move to saved only from a successful commit result.
- **FR-007**: A failed critical save MUST stay failed until a later commit succeeds; while failed, the tracker MUST
  report that critical persistence is unavailable so billable provider work can be paused.
- **FR-008**: No caller-visible result of a mutation (commit, restore, branch creation, checkpoint) MAY be produced
  before the store's commit has returned success; a failed commit MUST leave nothing visible to other readers.
- **FR-009**: The fallback choice MUST be an explicit open option defaulting to off; there MUST be no silent fallback.
- **FR-010**: Existing behaviour (MG-323 refusal of mismatched pragmas, read-only opens, migrations) MUST be preserved;
  the MG-323 error `ws.store.pragma` remains for foreign keys and synchronous mismatches that the policy refuses.
- **FR-011**: Network-location detection MUST be a pure text check of the path; the policy MUST NOT probe or contact any
  host, and no part of this feature opens a network connection.
- **FR-012**: Durability events and refusal messages MUST NOT contain the database path or any personal data.

### Key Entities

- **Durability report**: engine version, effective journal mode, synchronous level, foreign keys, classification
  (durable, fallback), warnings, whether opened read-only.
- **Durability event**: `durability.verified` event row in the workspace history carrying the report as JSON.
- **Save status**: state (clean, pending, saving, saved, failed), last committed token, sticky error.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of tested writable opens on a local disk the recorded durability event equals the modes read by
  an independent reader of the file.
- **SC-002**: In the fault test, 0 cases show "saved" at or before the moment of the final commit step, and 100% of
  injected final-step failures leave the status "failed" and nothing visible.
- **SC-003**: 100% of targets that cannot provide write-ahead logging are refused for writing without the explicit
  fallback choice; 0 silent fallbacks.
- **SC-004**: All existing workspace tests continue to pass unchanged in behaviour.

## Assumptions

- Process-kill and simulated I/O faults are tested; power-cut behaviour is not claimed (drives may acknowledge unsynced
  writes; ADR R3-0001).
- synchronous EXTRA (3) is accepted as "full or stronger".
- The in-memory engine target (which cannot use WAL) is a real, reproducible stand-in for "WAL unavailable"; a test
  hook additionally simulates a WAL refusal to exercise the rollback fallback on a real file.
- The UI header that shows the save status is built by the studio shell features (MG-392 onward); this feature provides
  the Qt-free status model and the adapter behaviour.
- This feature has no visual surface of its own; keyboard, screen-reader and contrast requirements for showing the
  save status apply to the shell header (MG-392 onward), which consumes the save-status model defined here.
- Revision and lock invariants are unchanged: every mutation still goes through the MG-322 compare-and-commit path.
- No new schema migration is needed: the existing events table stores the durability event.

## Non-goals

- Backups, archive export and WAL checkpoint scheduling (later MG-34x features).
- Claims of hardware-level or power-cut durability.
- Detecting cloud-sync folders or mapped network drive letters (only UNC paths are flagged here).
