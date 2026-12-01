# Feature Specification: MG-444 Agent overlay

**Feature Branch**: `444-mg-444-agent-overlay`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-444 Agent overlay: Show task coverage and pending changes on track/section cells. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Click resolves real task/proposal IDs; statuses not fabricated percent. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-443. The AI work shown here is what the song workspace already
stores: the durable composer-session record (its tasks with role and status, and its proposals with status, base
version and stored candidate), and the candidate versions that agents (workbench, composer session, MCP assistant)
store on draft branches. This feature only reads them; it changes nothing, sends nothing and starts nothing. The track
x section grid is the song's own tracks and sections.

## Clarifications

### Session 2026-11-30

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Against which version are candidates compared? → A: The current head of the main branch (the song the person sees). A candidate prepared against an older version still shows its differences from the current head, and is marked "prepared against an older version" (its parent version's token differs from the head token, or its proposal's stored base token differs).
- Q: When is a draft-branch version an "agent candidate"? → A: When the branch is a non-archived draft branch whose head version's author is "agent:<role>". Person-made alternatives (MG-442 template branches, kind alternative) are not AI work and are not shown.
- Q: How is a session proposal linked to its stored candidate? → A: By the candidate revision id stored in the session record; that candidate's branch is then not listed a second time. A stored revision id that is not found among candidate heads is reported "stored candidate not found".
- Q: What is counted as "changed" for a note? → A: A note with the same stable id on the same track whose start, length, pitch, velocity, articulation, motif or lock flag differs; it is counted in the cell of its new onset. Added/removed notes count in the cell of their onset in the candidate/base.
- Q: When does the overlay refresh? → A: On opening, when the song changes, and on an explicit Refresh; it never polls or sends anything.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where AI work is pending (Priority: P1)

The musician opens the AI overlay and sees a grid of tracks by sections. Each cell that pending AI work touches names
how many proposals or candidates change it, with the exact note counts (added, removed, changed) and the stored status
word of each (for example "staged", "waiting_review", "candidate"); chords and key changes appear on a harmony row.
Cells nobody touched are empty. No cell shows a percentage, a progress bar or an estimated time.

**Why this priority**: Visibility of what AI did and where, before deciding (human control).

**Independent Test**: With two stored candidates touching known notes, every grid cell's counts equal hand-computed
values, untouched cells are empty, and no text contains a percent sign or an estimate.

**Acceptance Scenarios**:

1. **Given** a candidate that changes 3 lead notes in the chorus and adds 2 bass notes in the verse, **Then** the lead/chorus cell shows ~3 and the bass/verse cell +2, both naming that candidate.
2. **Given** a candidate that changes a chord in the bridge, **Then** the harmony/bridge cell names it.
3. **Given** no stored AI work, **Then** the grid is empty and says so.

---

### User Story 2 - Click resolves the real ids (Priority: P1)

Selecting a cell lists everything in it with its real ids: the proposal id from the session record, the candidate
version id and its draft branch, the role and the stored status; a task of the same role is listed with its index and
status. The ids are exactly those stored in the workspace.

**Why this priority**: Acceptance - click resolves real task/proposal ids.

**Independent Test**: The ids listed for a cell equal the ids the test created in the workspace (proposal id, candidate
revision id, branch name), and every listed revision can be read back from the workspace.

**Acceptance Scenarios**:

1. **Given** a composer-session proposal "p2" with a stored candidate, **When** its cell is selected, **Then** the list shows "proposal p2", its candidate revision id and draft branch, exactly as stored.
2. **Given** a workbench or assistant candidate outside a session, **Then** it is listed by its draft branch and revision id with status "candidate".

---

### User Story 3 - Honest task coverage (Priority: P2)

Tasks record only their role and status. A task's coverage is shown in the cells of the proposals of the same role; a
task with no such proposal is listed separately as "scope not recorded" with its status. Proposals prepared against an
older version are marked as such; a proposal whose stored candidate cannot be found says so.

**Why this priority**: Truthful status; no invented scope.

**Independent Test**: A running task without proposals appears only in the "without a recorded track or section" list;
a stale proposal is marked; a missing candidate is reported.

**Acceptance Scenarios**:

1. **Given** a task "harmony: running" with no proposal, **Then** it is listed under "scope not recorded" with status running.
2. **Given** a proposal prepared against an older version, **Then** it is marked "prepared against an older version".

### Edge Cases

- No workspace (legacy mode): the panel says AI work is recorded only in a workspace.
- Unreadable session record: reported as unreadable; candidates are still shown.
- Candidates that add notes on tracks the song does not have: shown on a "new tracks" row.
- Notes outside every section: shown in an "outside sections" column.
- Archived branches and branches whose head was written by the person are not candidates.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The overlay MUST read only stored records: composer-session tasks and proposals from the latest checkpoint of the main branch, and agent-authored head versions of non-archived draft branches.
- **FR-002**: Each candidate MUST be compared with the main head by stable track and note ids; each difference counts in the cell (track, section containing the onset bar) - added, removed or changed - and chord/key differences on the harmony row.
- **FR-003**: Each cell MUST list the items touching it with kind, real id, role and stored status, and candidate revision id and branch when present.
- **FR-004**: Status MUST be the stored status word; the overlay MUST NOT show percentages, progress estimates or times.
- **FR-005**: Tasks MUST be placed only in cells of proposals of the same role; otherwise listed as "scope not recorded".
- **FR-006**: Proposals prepared against another base version MUST be marked; missing candidates MUST be reported.
- **FR-007**: Reading the overlay MUST NOT write to the workspace (no version, branch or checkpoint created or moved).
- **FR-008**: The grid and the detail list MUST be keyboard navigable with accessible names and text equivalents of each cell.
- **FR-009**: No network access.

### Key Entities

- **Overlay item**: kind (task, proposal, candidate), id, role, status, branch, revision, counts, notes.
- **Overlay cell**: track (or harmony / new tracks), section (or outside), items, counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of tested cells show exactly the hand-computed counts and items.
- **SC-002**: 100% of listed ids equal stored ids and resolve to readable workspace records.
- **SC-003**: No overlay text contains a percent sign or time estimate (checked over all fixtures).
- **SC-004**: Workspace branch heads, version count and latest checkpoint are identical before and after reading the overlay.

## Assumptions

- The panel is undocked until the studio shell hosts it; it refreshes when the song changes or on request.
- Accepting or rejecting proposals stays with the existing composer session and workbench panels; the overlay links by id only.
