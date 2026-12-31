# Feature Specification: Clear a lock, then edit, in two versions

**Feature Branch**: `feat/spec-ahead-4` | **Created**: 2026-12-22 | **Status**: Draft
**Input**: MG-1610 (CAP-0223 AC-3): clearing a lock is a person-only, attributed lock_change commit, and the unlocked material is then edited in
a separate commit; a single commit that both clears a lock and edits stays refused. Test `backlog.cap_0223.ac03_lock_clear_then_edit_two_commits`
[fail: a lock is cleared without attribution, or clearing and editing land in one commit].
**Source**: ledger MG-1610. Sibling acceptance tests MG-1608, MG-1609, MG-1611..1613 (CAP-0223 AC-1, 2, 4..6).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Which layer does the acceptance test drive? → A: The workspace service directly (one in-memory song), as the sibling CAP-0223 tests do;
  the command line and the studio reach the same service
- Q: What does "attributed" mean in the record? → A: The version's author is "user" and its recorded author type is the person, and the
  recorded operation is `lock_change`; a staged lock change is refused the same way as a committed one
- Q: Does "stores nothing" include staged changes and events? → A: Yes: after each refusal the branch head and the history length are
  unchanged

### Session 2026-12-30

Research's sentences of 2026-12-25 (ledger note of MG-1610), taken over as given.

- Q: May a command line clear a lock? → A: Only with `--allow-lock-override`; an agent session or a script without the flag is refused, and
  with the flag the version names its real driver (MG-1226)
- Q: Can undo, redo or restore clear a lock? → A: Yes, under the rule of MG-4688; an ordinary edit, a compile, a merge or an agent patch can't
- Q: Who is the author when the flag was used? → A: The override author of MG-1226, not "user"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Unlock and edit as two steps (Priority: P1)

A musician has locked a note so nothing changes it. They decide to change it after all. They first clear the lock, which is stored as its own
version recorded as theirs, then edit the note, which is stored as a second version. Trying to do both in one step is refused and stores
nothing, so the history always shows when a lock was lifted and by whom.

**Why this priority**: locks protect a musician's material; a lift that is hidden inside an edit, or made by someone else, breaks that trust.

**Independent Test**: on a song with one locked note: one step that unlocks and edits is refused; an agent or a plain edit that unlocks is
refused; the person's unlock alone is stored as a lock change by the person; an edit of the now unlocked note is stored as a second version.

**Acceptance Scenarios**:

1. **Given** a locked note, **When** the person sends one lock change that also changes the note, **Then** it is refused
   (`ws.service.lock_change_content`) and no version is stored.
2. **Given** a locked note, **When** an agent sends a lock change that clears it, **Then** it is refused (`ws.service.not_permitted`) and no
   version is stored.
3. **Given** a locked note, **When** the person sends an ordinary edit that clears the lock, **Then** it is refused (`ws.service.locked`) and no
   version is stored.
4. **Given** a locked note, **When** the person sends a lock change that only clears the lock, **Then** one version is stored whose record
   names the person as author and the operation `lock_change`, and the note is unchanged.
5. **Given** the unlocked note, **When** the person edits it, **Then** a second version is stored with the new note; history grows by exactly 2.
6. **Given** a locked note, **When** a script or an agent session clears it through the command line without the flag, **Then** it is refused
   (`ws.service.lock_override_required`) and no version is stored; **When** it does so with the flag, **Then** one version is stored whose
   author is the override author of that driver.
7. **Given** a locked note, **When** a compile, a merge or an approval sent by the person clears the lock, **Then** it is refused
   (`ws.service.locked`) and no version is stored.
8. **Given** the version that locked the note, **When** the person undoes it, **Then** the lock is cleared by the undo and the note is unchanged.

### Edge Cases

- A non-interactive command line clearing the lock without the override is refused; with it the version is recorded with the override author
  (existing rule, kept).
- The refusal of lock changes by an agent session that uses the flag is MG-4632, not this feature.
- An agent editing the unlocked note in the second step is allowed: only the lock lift is person-only.
- A lock change that also edits other material that was never locked: not covered by this rule (the rule protects the material locked
  before the change, as the service states); out of scope here.
- An agent sending a combined clear-and-edit: refused as not permitted first, since only the person may lift a lock.
- A locked section or track follows the same two-step rule (covered by existing tests; this feature proves it on a note).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Without `--allow-lock-override` only the person MAY clear a lock. An agent session or a script without the flag is refused and
  nothing is stored. A command line with the flag may clear it, and the version names its real driver (MG-1226).
- **FR-002**: A lock is cleared only by a lock change, or by undo, redo or restore under the rule of MG-4688. An ordinary edit, a compile, a
  merge or an agent patch that clears one is refused.
- **FR-003**: A lock change MUST NOT also change the content of the material it unlocks; such a change is refused, whether committed or
  staged, and the branch head and history stay unchanged.
- **FR-004**: A stored lock change MUST record the person as its author (author "user", author type person) and `lock_change` as its
  operation. With the override flag the author is the override author of MG-1226.
- **FR-005**: After a lock change, the unlocked material MAY be edited in a separate version.
- **FR-006**: Stored projects replay unchanged; no stored field is added.

### Key Entities

- **Lock change**: a version that changes lock marks only, recorded with its author and operation.

## Success Criteria *(mandatory)*

- **SC-001**: Every refused attempt (combined, agent, ordinary edit, compile, merge, approval, command line without the flag) stores 0 versions.
- **SC-002**: The allowed path stores exactly 2 versions, the first attributed to the person as a lock change.
- **SC-003**: The planted faults (attribution dropped; clear and edit accepted together) make the acceptance test fail.

## Assumptions

- The rules already exist in the workspace service (RP-179 C07 #6, C07-R3); this feature adds the CAP-0223 AC-3 acceptance test and proves
  them end to end on one song. No product change is expected; if a step fails, the fix belongs to this feature.
- Offline; no provider calls or spend in tests; no metric registry rows.
