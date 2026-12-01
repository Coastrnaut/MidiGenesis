# Feature Specification: MG-327 Document bridge

**Feature Branch**: `worktree-agent-adf6eb756eeebc91e` (spec directory `327-mg-327-document-bridge`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-327 Document bridge: Adapt StudioDocument to workspace service rather than separate mutable canonical state. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Manual edits and agent approvals share base revision and lock checks. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: ADR R3-0001 (docs/round3/adr/0001-workspace.md) "Ownership of musical state": the studio document
becomes a reader of the published head version and each edit gesture becomes one commit request through the single
compare-and-commit path; undo/redo become version moves. Builds on MG-320 (revision envelope and token), MG-322
(service, `ws.service.stale`), MG-324 (writer queue) and MG-326 (read models). Section 7 of autocreator.md: the old
studio stays available behind a migration flag until parity.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Which actor and kind does a studio gesture commit as? → A: The person (host gui); kind "manual_edit", or
  "lock_change" when the gesture changes the lock summary; approvals of assistant or workbench results use kind
  "approval"; undo/redo use kinds "undo"/"redo".
- Q: How does an approval learn its base revision? → A: The proposal carries the revision token observed when it was
  prepared; the bridge passes that token unchanged as the commit's base. It never substitutes the current head token,
  so a moved head is refused as stale (`ws.service.stale`).
- Q: What does the undo list contain and does it survive restart? → A: Revision ids committed by this document in this
  session, in order; it is in-memory (session scope) and starts empty after reopening, like the legacy undo stack after
  load. The persistent revision history remains in the workspace.
- Q: How is the "same lock check" demonstrated? → A: One table-driven core test submits a manual edit and an approval
  that touch the same locked note; both return `ws.service.locked` from the same service path, and both stale
  variants return `ws.service.stale`; the head token is unchanged after each refusal.
- Q: How is attach mode selected? → A: Migration flag: the studio option `workspaceDir` (command line
  `--workspace <dir>`) attaches the document to the workspace's main branch; without it the legacy document is used.
  Default off until parity (section 7).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every edit I make is a saved version (Priority: P1)

A musician working in a song workspace edits notes, chords, track settings or applies a generator. Each completed
gesture becomes exactly one new version of the song on the branch they are working on. What the studio shows is always
the latest committed version, never a private copy that could drift from what is stored.

**Why this priority**: Without this, the studio keeps a second mutable score and the workspace is not the single
authority (the stale-overwrite class the ADR removes).

**Independent Test**: Attach a document to a workspace, make three edits, reopen the workspace in a fresh document and
compare the score byte for byte with what the first document showed.

**Acceptance Scenarios**:

1. **Given** a document attached to a workspace branch at version N, **When** the person completes one edit,
   **Then** version N+1 exists in the workspace, its author is the person, and the document shows exactly its score.
2. **Given** an edit that fails validation, **When** it is attempted, **Then** no version is created and the document
   is unchanged, with the reason reported.
3. **Given** a document reopened on the same workspace, **When** it loads, **Then** it shows the head version and
   knows its revision token.

---

### User Story 2 - My edits and an assistant's approval cannot overwrite each other (Priority: P1)

While an assistant proposal was being prepared against version N, the musician edits the song (version N+1). Approving
the old proposal must not silently replace the musician's edit; it is refused as stale and the musician is asked to
review it again. Likewise a manual edit prepared against an older version than the head (for example after another
writer committed) is refused, not merged.

**Why this priority**: This is the feature's acceptance gate: manual edits and agent approvals share base revision
checks.

**Independent Test**: Record the base token of a proposal, commit a manual edit, approve the proposal with the old
token, observe refusal and an unchanged head.

**Acceptance Scenarios**:

1. **Given** a proposal prepared against token T, **When** the head is still T and the person approves, **Then** the
   proposal's score becomes the new head in one version with kind "approval".
2. **Given** a proposal prepared against token T, **When** the head moved to T' and the person approves, **Then** the
   approval is refused as stale, the head stays T' and the person sees "the song changed since this proposal was
   prepared; review it again".
3. **Given** a manual edit computed from token T, **When** another writer committed T' first, **Then** the edit is
   refused as stale and the document refreshes to T' without losing the other writer's change.

---

### User Story 3 - Locks protect material against both me and the assistant (Priority: P1)

Locked tracks, notes, chords and sections cannot be changed by a manual edit, by an approved proposal or by undo/redo
that would alter locked material without an explicit lock change by the person. Locking and unlocking are themselves
versions made by the person.

**Why this priority**: Same acceptance gate: one lock check for both paths.

**Independent Test**: Lock a track, attempt a manual edit of one of its notes and an approval of a proposal that moves
the same note; both are refused with the same lock error and the head is unchanged.

**Acceptance Scenarios**:

1. **Given** a locked track, **When** a manual edit changes one of its notes, **Then** it is refused naming the locked
   item.
2. **Given** a locked track, **When** a proposal that changes it is approved, **Then** it is refused with the same
   lock check.
3. **Given** the person toggles a lock, **When** the gesture completes, **Then** a version with kind "lock change" is
   created; an assistant can never change locks.

---

### User Story 4 - Undo and redo move between versions (Priority: P2)

Undo returns the song to the content of the previous version by appending a new version (history is never rewritten);
redo re-applies an undone version. A new edit after an undo clears the redo list.

**Why this priority**: Preserves the existing undo/redo behaviour on the new authority.

**Independent Test**: Edit twice, undo once, check the head content equals the first edit and the history has four
versions; redo restores the second edit's content.

**Acceptance Scenarios**:

1. **Given** two edits, **When** the person undoes, **Then** a new version with kind "undo" whose content equals the
   version before the last edit becomes the head.
2. **Given** an undo, **When** the person redoes, **Then** a version with kind "redo" restores the undone content.
3. **Given** undo is not possible (nothing edited in this session), **When** requested, **Then** nothing changes.

---

### User Story 5 - The classic studio keeps working (Priority: P2)

Without a workspace attached (the default until parity), the studio behaves exactly as before: .mgproj open/save,
recovery journal, in-memory undo. Saving to .mgproj from a workspace document exports the head version and does not
make the file a second authority.

**Why this priority**: Section 7 migration flag; legacy import is MG-333.

**Independent Test**: The existing studio document, editor and GUI regression tests pass unchanged; a workspace
document exports a .mgproj whose score equals the head.

**Acceptance Scenarios**:

1. **Given** no workspace, **When** the existing GUI tests run, **Then** they pass unchanged.
2. **Given** a workspace document, **When** Save to .mgproj is used, **Then** the file contains the head score and
   the workspace remains the authority.

### Edge Cases

- Edit that produces no change: no version, no error shown as a failure ("nothing changed").
- Workspace opened read-only (second instance): edits, undo, redo and approvals are refused with a read-only message;
  the document still shows the head.
- Storage failure during commit (disk full, I/O error, busy): no version, the document keeps showing the last
  committed head, the error is sticky until the next successful commit and is reported as "not saved".
- Undo whose target version would change material locked since then: refused by the lock check (person must unlock).
- Head moved by another writer between gestures: the document refreshes to the new head before computing the next
  edit; an in-flight edit computed from the old head is refused as stale.
- A proposal whose base token is empty or malformed: refused, never treated as "current".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A studio document MUST be able to attach to one workspace branch; while attached, the score it exposes
  MUST be the score of the latest committed version it observed (a read-only view), never a separately mutated copy.
- **FR-002**: Each successful edit gesture MUST create exactly one new version through the workspace's single
  compare-and-commit path, prepared against the revision token the document last observed.
- **FR-003**: Manual edits MUST keep the edited score exactly and mark an attached plan as detached (no recompilation).
- **FR-004**: A gesture that changes the lock summary MUST be committed as a lock change by the person; any other
  gesture that changes locked material MUST be refused.
- **FR-005**: Approval of an assistant or workbench result MUST name the revision token the result was prepared
  against and MUST go through the same compare-and-commit path and lock check as manual edits; a different head token
  MUST be refused as stale.
- **FR-006**: Undo/redo MUST be implemented as appending a version whose content equals the target version (kinds undo
  and redo), with the same stale and lock checks; redo MUST be cleared by a new edit.
- **FR-007**: After any refusal or failure the document MUST remain on the last committed version and report a typed
  reason (stale, locked, not permitted, read-only, no change, storage error).
- **FR-008**: The document MUST refresh to the newest head when it learns that another writer committed, and MUST
  notify its observers once per observed head change.
- **FR-009**: Without an attached workspace the document MUST behave exactly as before (legacy mode, default).
- **FR-010**: The attach mode MUST be selectable by a studio option (migration flag) without changing other panels.
- **FR-011**: The adaptation logic MUST be usable without Qt (CLI and MCP bridges reuse it) and covered by core-only
  tests.
- **FR-012**: Exporting .mgproj, MIDI or bundles from an attached document MUST read the head version; the export is a
  derivative, never a second authority.
- **FR-013**: Refusal reasons MUST be exposed as plain text through the existing document/panel status paths (readable
  by assistive technology); existing keyboard shortcuts (undo, redo, save) MUST keep working in both modes.
- **FR-014**: The bridge MUST make no network access and store no paths, credentials or account data; version reasons
  are the gesture labels only.

### Key Entities

- **Document bridge**: binds one branch of a workspace; holds the observed head snapshot and token, the undo and redo
  lists of version ids and the last error.
- **Edit request**: the score computed from the observed head, a label and its kind (manual edit, lock change).
- **Approval request**: a proposed score plus the base token it was prepared against.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the automated matrix, 100% of stale approvals and stale manual edits are refused and leave the head
  unchanged.
- **SC-002**: 100% of manual edits and approvals touching locked material are refused by the same lock check.
- **SC-003**: Reopening a workspace after N edits reproduces the exact score shown before (byte-identical canonical
  form) for N = 1, 10 and 50.
- **SC-004**: All pre-existing studio document and editor tests pass unchanged in legacy mode.
- **SC-005**: Each edit gesture creates exactly one version (version count increases by one per successful gesture).

## Assumptions

- Autonomous run; documented reversible defaults under the owner's standing instruction, not owner approvals.
- Commits are synchronous from the GUI thread's point of view in this feature (local disk, single small transaction);
  the writer queue can be substituted without changing the contract. Debounced gesture commits (~500 ms) are a later
  durability feature; the existing editors already commit once per completed gesture.
- The recovery journal stays for legacy mode; workspace checkpoints replace it in attached mode (MG-337 onward).
- Opening and creating `.mgworkspace` directories from menus and legacy .mgproj import are MG-333/MG-334 scope; this
  feature provides the attach API and a command-line/option flag.

## Non-goals

- New UI for history browsing, branches or merge (MG-377 onward).
- Debounce timers, sticky save banners and periodic checkpoints (MG-337 onward).
- MGL plan semantics beyond "manual edit detaches" (MG-328), workbench and composer session migration (MG-329, MG-330).
