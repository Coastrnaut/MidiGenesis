# Feature Specification: Per-project locking, follow-up (MG-2438, extends MG-325)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-2438 (rule-8 addition to the passed MG-325; source R8-165, unit CX013-0122). AC-1: a read-only second instance follows the writer's versions (the read-only screen), test backlog.r8_165.ac01, failing on a planted copy where MG-325 behaviour is reverted. AC-2: the studio window text and reopen-as-writable after the first window closes are not tested (RR03-0003). AC-3: a live lock cannot be claimed despite a stale "released" description; an unreadable description alone is a weaker case (codex-wave-009:248).

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: What does "follow" mean for the read-only opener: a pushed notice or a re-read? → A: A re-read: every branch read by the opener returns the stored head at that moment; push notices and the studio's refresh are part of the split MG-2438-gui (FR-001).
- Q: How is the stale "released" description planted? → A: The test rewrites the description text in the lock file while the holder process keeps the operating-system lock (the lock file is opened shared for writing and the lock covers a separate byte far past the text), so no product hook is needed; the holder gains only a "commit" command for User Story 1 (Assumptions).
- Q: Which planted copy stands for "MG-325 behaviour reverted"? → A: For AC-1, a read-only view that keeps the snapshot it opened with; for AC-3, an acquisition that treats a "released" description as free. Both are test-local copies; the product is never changed to plant them (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The read-only window follows the writer (Priority: P1)

The musician has the song open in one studio window (the writer). A second window opens the same project read-only (MG-325).
The writer commits new versions. The read-only window must show them when it re-reads: its view of the branch head moves to the
writer's newest version, the song it shows is that version's song, and it still cannot change anything.

**Why this priority**: AC-1; a read-only view that stays on the version it opened with would show the person old music as if
it were current.

**Independent Test**: A real second process holds the project as writer. This process opens it read-only and reads the head
(version 1). The writer commits version 2. Re-reading in this process returns version 2 with its song; a commit from this process
is still refused as read-only. A planted read-only view that keeps the head it opened with is rejected by the check.

**Acceptance Scenarios**:

1. **Given** a read-only opener and a live writer, **When** the writer commits a new version and the opener re-reads the branch, **Then** the opener sees the new head and its song.
2. **Given** that state, **When** the opener tries to commit, **Then** it is refused with the read-only code.

---

### User Story 2 - A stale "released" description never lets a live lock be taken (Priority: P1)

The lock file holds a small description of its holder, used only to explain who holds it. If that text says "released" while
the holder is still running and holding the operating-system lock (for example, a description written before a crash of an
earlier holder and not yet rewritten, or a holder that marked itself released and kept running), a second instance must still
open read-only, a takeover must still be refused, and the explanation must not claim the lock is free.

**Why this priority**: AC-3; the ownership decision must rest on the operating-system lock only, never on the text.

**Independent Test**: The test rewrites the holder's description to say "released" while the holder keeps the lock. A second open is
read-only with the holder's process number in the diagnosis; `tryUpgrade` returns false; the probe says held. A planted
acquisition that trusts the description claims the lock and is rejected by the check.

**Acceptance Scenarios**:

1. **Given** a live holder whose description says released, **When** another instance opens the project, **Then** it is read-only, the takeover is refused, and the message says the project is in use.
2. **Given** an unreadable description with a live holder, **When** another instance opens it, **Then** the same holds (the weaker case, already covered by MG-325, re-run).

---

### User Story 3 - Studio window text and reopen as writable (Priority: P2)

The read-only studio window says so in its title and status, and after the first window closes, the person's explicit reopen as
writable succeeds. This is studio window work: proposed split **MG-2438-gui** (AC-2).

**Why this priority**: AC-2 is GUI-only; its library half (an explicit handoff after release) is already tested by MG-325.

**Independent Test**: In the split.

### Edge Cases

- The writer commits while the opener is mid-read: the opener sees either the old or the new head, never a mix (each read is one store read).
- The writer ends (crash) while the opener is open: the opener stays read-only until the person asks to take over (MG-325, unchanged).
- A description that says "held" with no holder: the lock is free and is acquired, as now (MG-325's crash case).
- Stored projects replay unchanged: nothing in the stored workspace or the lock file format changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): A read-only opener MUST see the writer's newest committed version on every re-read of a branch, with that version's song.
- **FR-002** (AC-1): A read-only opener MUST stay unable to change the workspace while it follows the writer (read-only refusal code unchanged).
- **FR-003** (AC-3): Whether the lock is held MUST be decided only by the operating-system lock: a live holder whose description says "released" MUST make other openers read-only and refuse a takeover.
- **FR-004** (AC-3): The diagnosis for that case MUST name the holder's process and say the project is in use; it MUST NOT say the lock is free or released.
- **FR-005** (AC-1, AC-3): The tests MUST include planted copies the oracle rejects: a read-only view that keeps its opening head, and an acquisition that trusts the description.
- **FR-006** (AC-2): The studio window text and the reopen as writable are delivered by the split MG-2438-gui.

### Key Entities

- **Read-only opener**: a session that opened the project while another session holds the lock.
- **Holder description**: the diagnostic text in the lock file (process, app, version, start, session, state).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After the writer commits 1 new version, the read-only opener's next read returns it in 1 of 1 tries, and its commit is refused (test `backlog.r8_165.ac01_follower_sees_writer_versions`).
- **SC-002**: The planted view that keeps its opening head is rejected (test `backlog.r8_165.ac01_planted_stale_follower_rejected`).
- **SC-003**: With a live holder whose description says released, 3 of 3 checks hold (open read-only, takeover refused, probe held) and the message names the holder's process (test `backlog.r8_165.ac03_stale_released_live_holder`).
- **SC-004**: The planted acquisition that trusts the description is rejected (test `backlog.r8_165.ac03_planted_trusting_acquire_rejected`).

## Assumptions

- MG-325's lock and its tests stay as they are; this feature adds tests. A product fix is made only on a finding: in the workspace store's read path if the follower is stuck on an old head, or in the lock's diagnosis text (src/workspace_qt/project_lock.cpp) if it calls a live lock free or released. Today's in-use text ("The workspace is open in another MidiGenesis session (process N, ...)") already meets FR-004.
- The holder process used by the MG-325 tests gains one test command (commit a version); the stale description is written by the test itself while the holder keeps the lock.
