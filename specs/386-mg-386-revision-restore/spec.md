# Feature Specification: MG-386 Revision restore

**Feature Branch**: `worktree-agent-aec94cfe4f4226745` (spec directory `386-mg-386-revision-restore`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-386 Revision restore: Create a new revision from chosen historical state, preserve all intervening work. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Exact restored content hash, history still accessible. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 ("restore as new revision", "no history rewriting", named versions and
alternatives) and section 7 target "restore <= 3 primary actions". Builds on the service's existing restore operation
(kind restore, content of the target appended as a new version), MG-378 (restore target recorded in metadata), MG-379
(undo after a restore), MG-380 (named versions), MG-382 (active branch) and MG-383 (diff for a preview of what the
restore changes).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: What exactly is restored? → A: The whole content of the chosen version (score, plan state, constraints and lock
  summary), so the new version's content hash equals the chosen version's hash; partial restore is selective merge.
- Q: How are locks treated? → A: Like undo (the service rule for restore kinds): the target's lock state comes back;
  material that is locked in both versions cannot differ, so nothing locked is silently changed.
- Q: Which targets can be named? → A: A revision id of any branch, a branch name or id (its head) or a named version;
  the restore always lands on the person's active branch.
- Q: Is equal content restored as an empty version? → A: No: it is refused as nothing to restore.
- Q: How is "history still accessible" demonstrated? → A: After restores (and after reopening the workspace file in the
  studio test) every earlier version id still loads with its recorded content hash and the revision graph check with
  content verification reports no finding.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Go back to an earlier version without losing anything (Priority: P1)

The musician opens the version list of the active branch (or a named version, or a version of another branch), picks
one and restores it. A new version appears on the active branch whose content is exactly the chosen one; every version
in between stays in the history and can be restored again; undo brings back the version before the restore.

**Why this priority**: Restoring is the safety net of persistent history.

**Independent Test**: Make 5 versions, restore version 2: the new head's content hash equals version 2's; versions 3-5
remain reachable and verifiable; restoring version 5 again returns exactly to it; undo after a restore returns to the
pre-restore content.

**Acceptance Scenarios**:

1. **Given** a chosen earlier version, **When** restored, **Then** one new version is appended whose content hash equals
   the chosen version's hash; no version is removed or changed.
2. **Given** the restore, **When** the history is read, **Then** all intervening versions are listed and loadable.
3. **Given** the restore, **When** the person presses undo, **Then** the content before the restore is back.
4. **Given** the restored version, **When** its metadata is read, **Then** it names the restored target (MG-378) and a
   restore decision is recorded.

---

### User Story 2 - Restore from a named version or another branch (Priority: P2)

The person restores the content of a named version ("Before the bridge rewrite") or of a version on another branch onto
the active branch, still as a new version.

**Independent Test**: Restore by name and by a version of another branch; hashes equal; the source branch unchanged.

**Acceptance Scenarios**:

1. **Given** a named version, **When** restored by its name, **Then** the new head's content equals the named content.
2. **Given** a version of another branch, **When** restored, **Then** only the active branch gains a version.

---

### User Story 3 - See what a restore changes before doing it (Priority: P2)

Before restoring, the studio shows a plain summary of the differences between the current head and the chosen version
(MG-383 summary).

**Independent Test**: The preview summary equals the diff summary of head vs target; previewing writes nothing.

### Edge Cases

- Target equals the current content: refused as nothing to restore (no empty version).
- Locks: like undo, a restore brings back the target's lock state (a lock added after the target is removed by the
  restore, an earlier lock comes back); locked material that is locked in both versions is never changed.
- Unknown target or unreadable content: refused; nothing written.
- The head moved since the list was shown: refused as stale.
- Read-only workspace: preview works; restore refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A restore MUST append exactly one new version to the active branch whose content hash equals the chosen
  version's content hash.
- **FR-002**: No existing version, branch head (other than the active branch moving forward), name, candidate or
  checkpoint is changed or removed; all intervening versions stay reachable and verifiable.
- **FR-003**: The target may be named by revision id (any branch), branch name (its head) or named version.
- **FR-004**: The new version records the restore target (MG-378 metadata) and a restore decision with the person as
  actor; undo returns to the pre-restore content.
- **FR-005**: Restoring content equal to the head is refused (nothing to restore); stale, read-only and unknown targets
  are refused with nothing written; the service lock check applies (restore kinds may change lock state, as undo does).
- **FR-006**: A preview reports the differences (MG-383 summary) without writing.
- **FR-007**: The studio offers "Restore version..." from the keyboard with an accessible list of the branch history and
  named versions; the restore needs at most 3 primary actions (open, choose, confirm).
- **FR-008**: No provider or network is involved.

### Key Entities

- **Restore request**: active branch, base token, target (id, branch or name), reason.
- **Restore result**: new revision, token, restored target, content hash, decision.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture, restored content hash equals the target hash in 100% of restores (by id, branch and name).
- **SC-002**: After restores, the revision graph check reports 0 findings and every earlier version decodes with its
  recorded hash.
- **SC-003**: Every refusal case writes 0 versions, decisions and events.
- **SC-004**: The studio restore takes 3 primary actions (menu command, choose, confirm).

## Assumptions

- Restore copies the whole envelope (score, plan state, constraints, locks) of the target, as the existing service
  restore does; partial restore is selective merge (MG-384).
- A restore restores the lock state of the target as undo does (service rule for restore kinds); partial keeping of
  locked parts is selective merge (MG-384).
- No schema migration.

## Non-goals

- Deleting or rewriting history; restoring as a new workspace (recovery browser feature); partial restore.
