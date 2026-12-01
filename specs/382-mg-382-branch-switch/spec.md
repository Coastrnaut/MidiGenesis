# Feature Specification: MG-382 Branch switch

**Feature Branch**: `worktree-agent-aec94cfe4f4226745` (spec directory `382-mg-382-branch-switch`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-382 Branch switch: Switch active version and preserve workspace selection where possible. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Pending work remains attached to its branch; no accidental application across branches. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 "Persistent history and privacy" (full DAG of immutable revisions, named
versions, alternatives, branch heads, undo/redo) and section 6 (collaborative and autonomous work happens on isolated
draft branches; nothing reaches accepted main without the person). Builds on MG-377 (revision graph), MG-379 (durable
undo/redo per branch head), MG-380 (named versions), MG-381 (branch creation), MG-327 (document bridge), MG-329/MG-330/
MG-363 (stored candidates), MG-343 (checkpoint drafts per branch), MG-359 (sessions with a target branch), MG-366
(manual edit synchronization) and MG-434/MG-435/MG-419 (shared selection of tracks, range and notes).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: Where is the branch a work item was prepared for recorded, given that no schema migration is wanted? → A: As the
  branch id inside the existing records: an optional "branch" member of the MG-363 candidate record (new records only;
  old records keep their bytes and hash), a field of the workbench preview and composer proposal value, and the existing
  target branch of MG-359 sessions. Missing = "branch unknown".
- Q: Is "branch unknown" work refused when the active branch is not the branch of its base version? → A: No. Only the
  existing stale check applies (the active head must equal the base version), so earlier behaviour is unchanged (FR-011).
- Q: What does a switch save before leaving a branch? → A: The person's own pending debounced edit is committed to the
  branch it was made on (a normal manual-edit version), and unsaved MGL editor text is kept by an MG-343 manual
  checkpoint of the leaving branch. The switch itself writes no version, head, name or work record (FR-003).
- Q: How is a selected range carried? → A: Same ticks on the surviving selected tracks (the MG-435 remap rule); when no
  selected track survives, the range is cleared and counted as dropped.
- Q: How is "no accidental application across branches" demonstrated? → A: A fixture with two branches whose heads are
  the same version: every approval path (stored candidate, workbench preview, composer proposal, session candidate) is
  attempted on the wrong branch and must be refused with the version count, decision count and event count unchanged;
  then the same items are approved on their own branch successfully.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I switch to an alternative and keep working there (Priority: P1)

The musician has the accepted song on main and an alternative ("Darker chorus"). They choose the alternative in the
branch list. The studio now shows that branch's current version; every following edit, undo and redo belongs to that
branch. Switching back shows main exactly as it was left, with its own undo history.

**Why this priority**: Alternatives are useless if the person cannot move between them safely.

**Independent Test**: Edit main, create an alternative, switch, edit and undo there, switch back; compare main's head,
content hash and undo state with the values before the switch (unchanged) and the alternative's versions (all there).

**Acceptance Scenarios**:

1. **Given** main is active, **When** the person switches to an existing alternative, **Then** the shown version is that
   branch's head (same content hash) and the window states the active branch.
2. **Given** the alternative is active, **When** the person edits, undoes or redoes, **Then** only the alternative gains
   versions; main's head, content and undo state are unchanged.
3. **Given** the person switches back, **When** main is shown, **Then** its head, content and undo/redo availability equal
   what they were before the first switch.
4. **Given** a switch to the branch that is already active, **When** requested, **Then** nothing changes (no-op).

---

### User Story 2 - Pending work never lands on the wrong branch (Priority: P1)

A proposal, stored candidate or session task was prepared for the alternative. While main is active it is listed as
belonging to the alternative, and approving or applying it is refused with a plain message naming its branch - even
when main's current version happens to be the version the work was prepared against. Switching never rebases, reruns
or moves another branch's pending work. Returning to the alternative shows the work exactly as it was.

**Why this priority**: This is the acceptance criterion: no accidental application across branches.

**Independent Test**: Create work for branch A (stored candidate, pending proposal of a session targeting A, checkpoint
draft on A); create branch B at the same version as A's head; switch to B; try to approve each item; switch back to A.

**Acceptance Scenarios**:

1. **Given** a stored candidate prepared for branch A, **When** the person tries to approve it while branch B is active,
   **Then** it is refused (branch mismatch) and nothing is stored, even when B's head is A's head.
2. **Given** a session targeting A with pending candidates, **When** the person switches to B, **Then** no
   synchronization pass runs for that session's tasks on B: no new candidates, labels or rebases are recorded.
3. **Given** the person returns to A, **When** A is shown, **Then** A's pending proposals, candidates, tasks and checkpoint
   drafts are listed exactly as before (same ids, statuses and hashes).
4. **Given** work recorded before this feature without a target branch, **When** it is offered for approval, **Then** the
   existing stale check still applies (the head must equal its base version) and the work is labelled "branch unknown".

---

### User Story 3 - My selection follows me where it still makes sense (Priority: P2)

Selected tracks, the active track, selected notes and the selected range are carried over by stable identity when the
target branch still contains them; what cannot be carried is dropped and the studio says how much (e.g. "2 of 5
selected notes are not in this version").

**Why this priority**: Comparing alternatives at the same spot is the common workflow; losing the selection on every
switch costs actions.

**Independent Test**: Select tracks, notes and a range on main, delete some notes and a track on the alternative, switch;
the selection keeps exactly the surviving identities and reports the dropped counts.

**Acceptance Scenarios**:

1. **Given** selected notes that all exist in the target, **When** switching, **Then** the same notes are selected.
2. **Given** some selected notes or tracks missing in the target, **When** switching, **Then** only surviving ones stay
   selected, the dropped counts are reported, and the active track falls back to none when it was dropped.
3. **Given** a selected range, **When** switching, **Then** the same ticks are kept on the surviving tracks; when no
   selected track survives the range is cleared and reported.

---

### User Story 4 - Unsaved drafts and pending saves stay with their branch (Priority: P2)

A not yet committed edit (autosave debounce) is committed to the branch it was made on before the switch; unsaved MGL
editor text is checkpointed with that branch. If that save fails, the switch is refused and the save error stays
visible; nothing is written to the target branch.

**Independent Test**: Start a debounced edit on A, switch to B; A holds the edit as a version, B is unchanged. Inject a
save failure; the switch is refused and A's pending edit is still pending.

**Acceptance Scenarios**:

1. **Given** a pending debounced edit on A, **When** switching to B, **Then** the edit is committed to A first.
2. **Given** a save failure while flushing, **When** switching, **Then** the switch is refused and the active branch,
   pending edit and error banner remain.

### Edge Cases

- Unknown branch name or id: refused (unknown branch); the active branch stays.
- Archived branch: refused with a plain message (archived branches are not edited).
- Read-only workspace (second instance): switching is allowed for viewing; nothing is written by the switch itself, and
  edits stay refused as read-only.
- A head that moved because another writer committed: the switch shows the current head of the target (fresh read).
- Target version whose stored content fails verification: refused (content error), the previous branch stays active.
- Switching during a pointer drag: the transient drag is cancelled first; no partial edit is stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to make any non-archived branch the active branch; the shown version is that
  branch's verified current head.
- **FR-002**: After a switch, every edit, lock change, MGL compile, undo, redo and approval targets only the active
  branch; the undo/redo state shown is the active branch's durable state.
- **FR-003**: A switch MUST NOT create versions, move any branch head, change any name, candidate, proposal, task,
  session or checkpoint (it writes nothing to the song history).
- **FR-004**: Pending work (stored candidates, session proposals, workbench previews, session tasks) MUST record the
  branch it was prepared for; applying it while a different branch is active MUST be refused with a branch-mismatch
  error naming both branches, before any write, independent of whether the heads hold the same version.
- **FR-005**: The manual-edit synchronization of a session MUST run only while the session's target branch is active;
  switching to another branch runs no pass, and switching back runs a pass only from the last version observed on that
  branch.
- **FR-006**: The person MUST be able to list, per branch, its pending work (pending proposals, candidates and
  unfinished tasks of sessions targeting it) and its latest checkpoint drafts, without switching.
- **FR-007**: Selection (tracks, active track, notes, range) MUST be carried by stable identity; surviving identities
  are kept, others dropped and counted; the carried selection is deterministic for equal inputs.
- **FR-008**: A pending debounced edit and unsaved drafts MUST be saved to the branch they belong to before the switch;
  a failed save refuses the switch.
- **FR-009**: Refusals use stable codes (unknown branch, archived, branch mismatch, content, pending save) with plain
  messages; the previous active branch remains active on every refusal.
- **FR-010**: The switch is available from the keyboard and has an accessible name; the active branch is shown as text,
  not by colour only.
- **FR-011**: Existing behaviour is preserved: opening a workspace starts on main; stale and lock checks of approvals are
  unchanged; work without a recorded branch keeps the existing stale-check behaviour.
- **FR-012**: Switching involves no provider, network request, dispatch or approval; messages contain branch names and
  ids only (no paths, prompts or credentials).

### Key Entities

- **Active branch**: view state of one studio window naming the branch every gesture targets; not part of the history.
- **Pending work item**: a candidate, proposal, preview or task together with the branch it was prepared for.
- **Carried selection**: the selection mapped onto the target version plus counts of dropped tracks, notes and range.
- **Branch work summary**: per branch, its head, pending items and latest checkpoint drafts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the switch round-trip fixture, main's head, content hash and undo state are identical before and after
  (0 differences) and every version made on the alternative remains reachable.
- **SC-002**: 100% of cross-branch approval attempts in the fixture (candidate, workbench preview, composer proposal,
  stored session candidate) are refused with 0 versions, decisions or events written.
- **SC-003**: A switch to another branch and back records 0 synchronization records for a session targeting the
  original branch.
- **SC-004**: Selection carry over 1,000 seeded random selections matches an independent oracle exactly.
- **SC-005**: Switching takes one action from the branch list (target: <= 1 primary action, autocreator section 7).

## Assumptions

- The active branch is window view state and is not remembered across restart (opening starts on main, as today);
  remembering it is a later view-preference feature.
- Archived branches are retired; switching to them is refused rather than offered read-only.
- Work recorded before this feature has no target branch; it remains approvable under the existing stale check and is
  labelled "branch unknown" (no migration of old records).
- No schema migration is needed: the target branch is recorded inside existing records (candidate record JSON, preview
  value, session target branch).

## Non-goals

- Merging or comparing branches (MG-383..MG-385), restoring old versions (MG-386), deleting or archiving branches.
- Rebasing pending work from one branch onto another (a person can only do that by an explicit later merge feature).
