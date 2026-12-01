# Feature Specification: MG-366 Manual edit synchronization

**Feature Branch**: `366-mg-366-manual-edit-synchronization`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-366 Manual edit synchronization: On edit/undo/branch switch, update revision and re-evaluate pending tasks. Acceptance: Stale agent cannot overwrite later manual changes; safe disjoint rebase tested."

**Dependency**: MG-365 (rebase and conflict staging). Builds on the MG-327 document bridge (each gesture is one compare-and-commit; undo/redo append versions), MG-364 dependency invalidation and MG-363 candidates.

## Clarifications

### Session 2026-11-30

Resolved autonomously with documented, reversible defaults (round 3 agent rules); none is an owner approval.

- Q: Where does synchronization hook in? → A: A small synchronizing wrapper around the person's document bridge: its edit, undo, redo and branch-switch calls perform the gesture through the bridge (unchanged compare-and-commit) and, when the gesture produced a new version, run one pass. The studio and CLI can adopt the wrapper later; the bridge itself is unchanged.
- Q: Which candidates are pending? → A: The stored candidates of the supplied tasks that carry no stale label and have no recorded outcome (rebased or conflict) for the current version, and whose base is not the current version. A rebased candidate is itself pending in later passes.
- Q: What does a branch switch re-evaluate against? → A: The new branch's head; the wrapper re-attaches its bridge to that branch, so later approvals target it. Candidates keep their original base; MG-365 compares base and current content regardless of branch.
- Q: Are task stale labels and candidate rebases both performed for the same change? → A: Yes: tasks are labelled by MG-364 (a stale task needs new work), candidates are rebased or staged by MG-365 (a rebased candidate is valid work on the new version). A stale-labelled candidate is not rebased.
- Q: Does the pass verify the stale-overwrite guarantee itself? → A: No: the guarantee is the service's compare-and-commit (stale tokens refused); the pass never approves. Tests demonstrate both the refusal and the safe rebase.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My manual edits always win over late agent results (Priority: P1)

While roles are working, the person keeps editing: changes a note, undoes, redoes, switches to another branch. Every such gesture produces a new accepted version. Any agent result prepared against an older version can never overwrite these later manual changes: approving it as-is is refused as stale, and a stale agent's direct commit attempt is refused too. The person never loses an edit because an agent finished later.

**Why this priority**: The acceptance "stale agent cannot overwrite later manual changes".

**Independent Test**: Store an agent candidate, make a manual edit in the same bar and track, then try to approve the original candidate and to commit the agent's version directly with the old base token: both refused; the manual edit is still in the accepted version.

**Acceptance Scenarios**:

1. **Given** a candidate prepared on version N and a manual edit making version N+1, **When** the original candidate is approved, **Then** it is refused as stale and version N+1 is unchanged.
2. **Given** the same, **When** an agent tries to commit its version with the base token of N, **Then** it is refused as stale.

---

### User Story 2 - After each gesture, pending work is re-evaluated (Priority: P1)

After each edit, undo, redo or branch switch, MidiGenesis records the new current version and re-evaluates the pending work of the session's tasks: tasks whose required inputs changed are labelled stale (MG-364); each pending candidate is rebased onto the new version when nothing collides (MG-365, rechecked, ready for approval with the manual change preserved) or staged for review as a conflict. Unaffected tasks and candidates stay as they are. The person sees a short summary of what happened (counts and names; no invented progress).

**Independent Test**: Two pending candidates (chorus bass, verse drums). A manual edit in the verse: the bass candidate is rebased and approvable with the verse edit preserved; the drum candidate conflicts and is staged for review; the summary lists exactly that.

**Acceptance Scenarios**:

1. **Given** a disjoint manual edit, **When** synchronization runs, **Then** the affected candidate is rebased, rechecked and approvable, and approval keeps the manual edit.
2. **Given** an undo of the manual edit, **When** synchronization runs again, **Then** candidates are re-evaluated against the undone version the same way.
3. **Given** a switch to a draft branch, **When** synchronization runs, **Then** pending candidates are re-evaluated against that branch's head; candidates are never rebased onto a branch other than the one the session targets unless the person switched the session to it.

---

### User Story 3 - Synchronization is safe to repeat and never sends anything (Priority: P2)

Running synchronization twice for the same version changes nothing the second time. It never dispatches work to a provider, never approves, and never moves a branch other than through the person's own gesture. If the workspace is read-only, the evaluation is reported but nothing is stored.

**Independent Test**: Repeat a pass: no new records; no branch head moved by the pass itself.

### Edge Cases

- A gesture refused by the workspace (stale, locked): no new version, no synchronization pass.
- Undo back to exactly the candidate's base content: candidates are unchanged (nothing to rebase).
- Several gestures in a row: each pass uses the then-current version; earlier rebased candidates are re-evaluated again.
- A candidate whose recheck fails on the new version: staged for review as a conflict.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every manual edit, undo, redo and branch switch MUST be followed by a synchronization pass against the resulting current version of the session's target branch.
- **FR-002**: A pass MUST label tasks whose required inputs changed (MG-364) and, for each pending candidate (not stale-labelled and not already rebased or staged for the current version), rebase it or stage it as a conflict (MG-365).
- **FR-003**: Approving a candidate prepared on an older version MUST be refused as stale; only a candidate rebased onto the current version can be approved, and its approval MUST preserve all later manual changes.
- **FR-004**: An agent result MUST never overwrite the accepted song: agents cannot commit to the main branch at all, and a person's approval prepared against an older version is refused as stale.
- **FR-005**: A pass MUST return a summary: current version, tasks labelled stale, candidates rebased, staged for review and unchanged.
- **FR-006**: Passes MUST be idempotent per version, MUST NOT dispatch work, approve or move branches, and on a read-only workspace MUST report without storing.

### Key Entities

- **Synchronization pass**: the re-evaluation after one gesture, with its summary.
- **Pending candidate**: a stored candidate of a session task that is neither stale-labelled nor approved.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 of the tested stale approvals or stale agent commits change the accepted version.
- **SC-002**: 100% of disjoint candidates are rebased and their approval preserves every manual edit made before it.
- **SC-003**: A repeated pass for the same version creates 0 new records.

## Assumptions

- The session's tasks and their read sets are supplied by the caller (MG-359/360 sessions provide them once on main); this feature does not change task lifecycle states.
- Branch switch means the person changes the branch the session works on; candidates are re-evaluated against that branch's head.
