# Feature Specification: MG-335 Workspace health

**Feature Branch**: `worktree-agent-a54e08f268e5d07b4` (spec directory `335-mg-335-workspace-health`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-335 Workspace health: Expose integrity, last commit, disk-space and read-only state with actionable error. Acceptance: corrupt or full-disk fixtures refuse writes without modifying valid history."

**Design basis**: autocreator.md section 5 commit protocol step 5 ("handle busy, disk full, permissions, corruption";
"Save failures are sticky and actionable, pause further paid requests when critical persistence is unavailable");
section 4 ("Error banners specify what is safe, what remains unsaved and what to do"); ADR R3-0001 "Durability and
backup" (typed disk-full, permission and corruption errors); MG-323 adapter integrity checks; MG-332 command line.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Which store failures make the write guard sticky? → A: `ws.store.disk_full`, `ws.store.io`, `ws.store.corrupt`
  and `ws.store.permission` from a write transaction or its commit; busy and stale are not sticky (retryable).
- Q: What does a recheck consist of? → A: Free space at or above the margin and integrity ok; only then the sticky
  failure is cleared.
- Q: Is the full integrity check run before every write? → A: No: it runs at open of a writing command (and on
  explicit health); each write checks free space and the remembered state, so normal saves stay fast.
- Q: How is "read-only" determined? → A: Another session holds the project lock, the store was opened read-only, or
  the database file has the read-only attribute / the folder is not writable.
- Q: What is the exit code of `health`? → A: 0 when writes are allowed, 5 when integrity fails or is unknown, 7 when
  writes are refused for space or read-only reasons.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See whether a song workspace is healthy (Priority: P1)

The musician asks for the health of a workspace and sees, in plain words: whether its stored data is intact, the last
saved version (number, time, author), how much free space the drive has, whether the workspace is read-only (opened by
another session, or the file or folder cannot be written), and whether new changes can be saved. Every problem comes
with what is safe, what is at risk and what to do.

**Why this priority**: Knowing the state before a long session or after a crash prevents losing work.

**Independent Test**: Report health of a clean workspace (healthy, writes allowed, last version shown); of a workspace
held by another session (read-only, writes not allowed, "close it there"); of a damaged copy (not intact, writes not
allowed, "restore a backup or export an intact version").

**Acceptance Scenarios**:

1. **Given** a clean workspace, **When** health is checked, **Then** it reports intact, the last version's number,
   time and author, the free space, not read-only and writes allowed.
2. **Given** a workspace open in another session, **When** checked, **Then** it reports read-only with the holder and
   writes not allowed.
3. **Given** a damaged copy, **When** checked, **Then** it lists the problems and writes are not allowed; the copy is
   not modified by the check.

---

### User Story 2 - Damaged workspaces refuse writes (Priority: P1)

When a workspace's stored data fails its integrity check, every attempt to save a change is refused before anything is
written, with an actionable message, so a damaged file is never made worse and the intact history stays as it is.

**Why this priority**: Writing into a damaged database can destroy the remaining intact history.

**Independent Test**: On a damaged copy, run a write command: refused with the corrupt code, file bytes unchanged; the
original still accepts the same write.

**Acceptance Scenarios**:

1. **Given** a damaged workspace, **When** a change is submitted, **Then** it is refused, nothing is written, and the
   message says the stored history is untouched and how to recover.

---

### User Story 3 - Low or full disk refuses writes without harming history (Priority: P1)

When the drive's free space is below the safety margin, or a save fails because the disk is full, further saves are
refused with a message that says what is safe (all committed versions) and what to do (free space, then retry). A
failed save never leaves a partial version, and after space is freed saving works again.

**Why this priority**: Disk-full is the most common real-world save failure.

**Independent Test**: With a free-space probe reporting less than the margin, a commit is refused and history is
unchanged; with an injected disk-full failure during commit, history is unchanged and later writes are refused until a
recheck finds enough space, after which a commit succeeds.

**Acceptance Scenarios**:

1. **Given** free space below the margin, **When** a change is submitted, **Then** it is refused and history is
   unchanged.
2. **Given** a commit that fails with disk full, **When** the failure is reported, **Then** history is unchanged and
   further writes are refused (sticky) until a recheck passes.
3. **Given** space freed, **When** health is rechecked, **Then** writes are allowed again.

### Edge Cases

- Free space cannot be determined: reported as unknown; writes allowed (no false refusal) with a note.
- Workspace file attribute read-only or folder not writable: reported read-only with "check file permissions".
- Database cannot be opened at all (damaged header): health reports "cannot open" with exit 5 and the same recovery
  action; there is nothing to write into.
- Integrity check itself fails to run: reported as "integrity unknown" and writes refused (conservative).
- Health check never repairs, never takes the project lock and never writes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Health MUST report: integrity (ok, problems, unknown), last committed version (sequence, id, time,
  author), free space and the safety margin, read-only state with its cause, and whether writes are allowed.
- **FR-002**: Every issue MUST carry a code, a plain message and an action (what is safe, what to do).
- **FR-003**: Writes MUST be refused before any write when integrity is not ok or unknown, free space is below the
  margin, or a previous save failed with disk full or an I/O error and no recheck has passed since.
- **FR-004**: A refused or failed write MUST leave the committed history unchanged (same versions, same head).
- **FR-005**: The default safety margin MUST be 64 MiB and adjustable per command.
- **FR-006**: The health check MUST not modify the workspace or take the project lock.
- **FR-007**: The health model and write guard MUST work without Qt; free space and integrity probes are supplied by
  the host.
- **FR-008**: The workspace command line MUST offer `health` and apply the guard to all its write paths (command,
  create is exempt for an empty directory, import).

### Key Entities

- **Health report**: integrity, last commit, space, read-only, writes allowed, issues.
- **Health issue**: code (ws.health.corrupt, ws.health.integrity_unknown, ws.health.low_space,
  ws.health.save_failed, ws.health.read_only), message, action.
- **Write guard**: wraps the store, checks before each write transaction, remembers a failed save until recheck.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of corrupt and full-disk fixtures refuse writes with the documented code.
- **SC-002**: In 100% of refused or failed writes the history (version list and head token) is identical before and
  after.
- **SC-003**: 100% of issues include an action sentence.
- **SC-004**: Health checks leave database and lock files byte-identical.

## Assumptions

- Disk-full is simulated by a free-space probe below the margin and by an injected commit failure (memory store), not
  by filling a real drive; real SQLITE_FULL mapping is the MG-323 adapter's `ws.store.disk_full`.
- Corruption is simulated with a damaged copy whose first page is intact (opens, fails integrity).
- Non-goals: automatic repair, backups (MG-34x), studio banner wiring (shell features), network drive detection.
