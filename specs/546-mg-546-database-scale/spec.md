# Feature Specification: MG-546 Database scale

**Feature Branch**: `worktree-agent-a2e7e24cc65b3bdef` (spec directory `546-mg-546-database-scale`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-546 Database scale: Profile thousands of revisions, tasks, candidates, and WAL growth. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Index queries and bounded memory; no history pruned silently. Preserve existing functionality and approved Round 3 decisions."

**Context**: A song's workspace keeps its full history (AutoCreator section 5: immutable revisions, preserved
candidates, no silent deletion). After weeks of work and many AI sessions it holds thousands of versions, tasks and
candidates, and its write-ahead log grows between folds. Nobody has measured how opening the workspace, reading
history, finding tasks and candidates, and committing behave at that size, whether every lookup the store performs
uses an index rather than reading a whole table, whether memory stays bounded as history grows, or whether anything
removes history. This feature builds large real workspaces through the normal service and storage paths, profiles
them, checks the query plans of the store's lookups, and fixes any lookup that reads a whole growing table.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals.

- Q: How large is "thousands"? → A: Two sizes built the same way: 1,000 and 5,000 committed versions (each a one-note change of a 300-note, 16-bar seven-track stress song, so 5,000 full score versions stay within a few hundred MB; the bytes per version are reported), with one session per 50 versions, one task per version (5,000 tasks) and one candidate per task, plus a proposal and decision for every tenth candidate; events and checkpoints as the service writes them.
- Q: What does "index queries" mean in a checkable way? → A: For every lookup the store performs on a table that grows with history (revisions, revision parents, branches, checkpoints, sessions, tasks, task dependencies, candidates, proposals, decisions, events), the database's own query plan for that statement must use an index or the primary key - no full-table scan and no temporary sort over the table. Scans found are fixed by adding indexes in a new, pinned schema migration (existing databases upgrade in place; nothing is rewritten or dropped).
- Q: What does "bounded memory" mean? → A: Opening the workspace and running the profiled lookups must not load history it does not need: the peak working set measured at 5,000 versions may exceed the one at 1,000 versions by at most 25% (history grew 5x), and no lookup returns more rows than its limit.
- Q: How is "no history pruned silently" shown? → A: Row counts of every history table and the set of version identifiers are recorded before and after reopening the workspace, folding the write-ahead log (TRUNCATE) and running journal maintenance; they must be identical, and every recorded version can still be read and verified.
- Q: How is WAL growth profiled? → A: The write-ahead log size is sampled every 250 commits while building (with the store's automatic fold as configured) and after an explicit TRUNCATE fold; the samples are reported, and the log after the fold must be 0 bytes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Large histories stay fast to open and browse (Priority: P1)

A musician with thousands of versions opens the song and browses its history, tasks and candidates; the time for
opening, the newest history page, reading an old version, a session's tasks and a task's candidates are measured at
1,000 and 5,000 versions.

**Independent Test**: The profiler builds both workspaces and reports p50/p95 per lookup with the counts of rows.

---

### User Story 2 - Every lookup uses an index (Priority: P1)

**Independent Test**: The query-plan check lists every profiled statement with its plan; none reads a whole growing
table; a statement that does fails the check (negative test with an index removed in a scratch copy).

---

### User Story 3 - Memory bounded, nothing pruned (Priority: P1)

**Independent Test**: The profiler reports peak working set at both sizes (ratio <= 1.25) and identical row counts
and version sets before/after reopen, fold and maintenance; every version verifies.

### Edge Cases

- A workspace created before the new migration: upgraded in place on open, counts unchanged (migration test).
- Write-ahead log not foldable while a reader is open: reported as measured (busy), not hidden.
- Disk full or permission errors: out of scope here (MG-337 durability covers them).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A profiler MUST build workspaces of 1,000 and 5,000 versions with sessions, tasks, candidates,
  proposals and decisions through the service and storage port (no direct table writes).
- **FR-002**: It MUST time open, newest history page (100), old version read with verification, session tasks,
  task candidate lookup, proposals by status, decisions page, latest checkpoint and commit, reporting p50/p95.
- **FR-003**: It MUST record the write-ahead log size during building and after a TRUNCATE fold.
- **FR-004**: The query plan of every store statement on a growing table MUST use an index or primary key; findings
  are fixed with a new pinned migration and a migration test.
- **FR-005**: Peak memory at 5,000 versions MUST be at most 1.25 x that at 1,000 versions.
- **FR-006**: Row counts and version identifiers MUST be identical before and after reopen, fold and maintenance;
  every version verifies.
- **FR-007**: Measurements and checks are offline, in temporary directories, and recorded as evidence with hardware
  and load.

### Key Entities

- **Scale report**: per size, build time, counts, WAL samples, lookup timings, query plans, peak memory, pruning check.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of profiled statements on growing tables use an index or primary key after this feature.
- **SC-002**: Peak working set ratio (5,000 / 1,000 versions) <= 1.25.
- **SC-003**: Zero differences in history row counts and version sets across reopen, fold and maintenance.
- **SC-004**: Existing workspace and schema tests pass (schema version updated deliberately where pinned).

## Assumptions

- A 300-note, 16-bar stress song (MG-543 generator) as the versioned content: every version stores its full score blob (content-addressed), so the song size bounds the test database; larger songs scale storage linearly per version and are measured by MG-542 open/save.
- Non-goals: compaction or archival of history (would prune), optimizing blob storage, multi-writer concurrency.
