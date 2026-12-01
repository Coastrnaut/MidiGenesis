# Feature Specification: MG-392 Shared presentation model

**Feature Branch**: `worktree-agent-ae993ddbb57e86810` (spec directory `392-mg-392-shared-presentation-model`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-392 Shared presentation model: Build revision-tagged workspace view model and command dispatcher. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: All five workspaces read same revision; no duplicated ownership. Preserve existing functionality and approved Round 3 decisions."

**Context**: Studio 2.0 (AutoCreator section 4, MG-309 information architecture) presents one song through five task
workspaces (Compose, Edit, Arrange, Analyze, History) and two presentation levels. The studio document (legacy mode)
or the song workspace (attached mode, MG-327) is the single owner of the music. Today every panel observes the
document directly and every menu, shortcut and button calls its own code path. This feature adds the shared layer the
new shell is built on: one revision-tagged view of the song that all workspaces read, shared view state (current
workspace and level), and one command dispatcher through which a command does the same thing from any entry point.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Does the model keep its own immutable copy of the song for views to read? → A: No. It keeps a non-owning reference to the owner's current song plus the revision token; the owner (studio document / song workspace) is the only holder. A view that needs the song after a publish reads it again; reading an old reference across publishes is not allowed.
- Q: Is any presentation state persisted? → A: Not by this feature. Workspace and level are view state held in memory; their persistence across sessions belongs to the workspace switcher (MG-393) and is stored in per-user settings, never in the song.
- Q: How is "all five workspaces read the same revision" demonstrated? → A: A Qt-free randomized check attaches five views (one per workspace), interleaves publishes and partial reads, and asserts after each full read round that every view's last-read revision and song reference equal the owner's; plus a studio window test that publishes on every document change (edit, undo, redo; legacy and attached) and compares the model with the document's revision token.
- Q: Which commands move to the dispatcher in this feature? → A: Undo and Redo (existing `actionUndo`/`actionRedo`), routed through the dispatcher in both the classic and the new shell with keys and menus unchanged; later shell features register their own commands. Other existing actions keep their current direct paths until their workspace is built (no behaviour change).
- Q: What happens when a handler is called with a revision that turns stale during the handler? → A: The dispatcher checks the caller's revision once before calling; the handler's own commit path (MG-327 compare-and-commit) remains the authority for stale refusals during the commit.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every workspace shows the same version of the song (Priority: P1)

A musician edits a note in one workspace, then looks at another. Every workspace shows the song as of the same
committed revision, with the same revision label; no workspace shows an older copy or a private copy.

**Why this priority**: The acceptance of this feature; without it the workspaces could drift apart and a stale view
could be used to make a change.

**Independent Test**: Attach the five workspace views to the shared model, publish a sequence of revisions (edits,
undo, redo, a workspace-attached commit), let each view read, and verify that all five report the same revision and
the same song object as the owner after every publish.

**Acceptance Scenarios**:

1. **Given** five workspace views attached, **When** the owner publishes revision R and each view reads, **Then** all
   five report revision R and refer to the owner's song (not a copy).
2. **Given** a view that has not read since the last publish, **When** consistency is checked, **Then** that view is
   reported as behind, by name and by the revision it last read.
3. **Given** the studio in legacy mode and in attached workspace mode, **When** the song changes, **Then** the
   published revision equals the document's revision token in both modes.

---

### User Story 2 - A command does the same thing from every entry point (Priority: P1)

The musician can undo from the menu, the keyboard, a button in the History workspace or command search; each entry
point runs the same command with the same checks and the result is the same.

**Why this priority**: AutoCreator section 4 requires one command dispatcher; duplicated paths are a known source of
inconsistent behaviour (MG-302 baseline review).

**Independent Test**: Register commands, dispatch them with different sources, verify one handler call per dispatch,
the recorded source, and identical refusals (unknown, disabled, read-only, stale revision) regardless of source.

**Acceptance Scenarios**:

1. **Given** a registered command, **When** it is dispatched from a menu and from a shortcut, **Then** the same
   handler runs once per dispatch and the log records both sources against the revision current at that time.
2. **Given** a command that changes the song and a read-only workspace, **When** it is dispatched, **Then** it is
   refused with a read-only code and the handler is not called.
3. **Given** a command dispatched with the revision the caller saw, **When** the song changed since, **Then** it is
   refused as stale and nothing runs.
4. **Given** an unknown or disabled command, **When** it is dispatched, **Then** it is refused with a distinct code and
   nothing runs.

---

### User Story 3 - Shared view state (Priority: P2)

The current workspace and presentation level are part of the shared model, so every part of the shell (tabs, menus,
header) agrees which workspace is shown. Changing them never changes the music, the revision or the selection.

**Why this priority**: Needed by the workspace switcher (MG-393) and the presentation levels (MG-394, MG-395).

**Independent Test**: Change workspace and level; verify listeners are notified once per real change, the published
revision is unchanged and the song is untouched.

**Acceptance Scenarios**:

1. **Given** the Compose workspace, **When** Edit is selected, **Then** listeners are told once, and the revision and
   song are unchanged.
2. **Given** Edit is current, **When** Edit is selected again, **Then** nothing is notified.

### Edge Cases

- A publish without a song (null) is refused and the previous view stays current.
- Publishing the same revision twice (e.g. a repaint request) does not advance the serial and does not mark views
  behind.
- A view detached while another publish happens is no longer reported.
- A command handler that fails returns its own error; the dispatcher records it and does not retry.
- Registering a command twice or with an empty identifier is refused.
- A listener that unsubscribes itself during notification does not break the notification of others.
- The dispatch log is bounded (most recent entries kept) so a long session does not grow without limit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The model MUST hold exactly one current song view: revision identifier, a publish serial, a reference
  to the owner's song and a read-only flag. It MUST NOT store a copy of the song, plan, locks or track list.
- **FR-002**: Only the song's owner publishes; each publish of a different revision MUST advance the serial and notify
  listeners once; a publish of the same revision with the same song MUST be a no-op.
- **FR-003**: Views MUST attach with a workspace and a name, read the current song view through the model and be
  reported with the revision and serial they last read; the model MUST report whether every attached view has read
  the current serial.
- **FR-004**: The model MUST define the five workspaces (Compose, Edit, Arrange, Analyze, History) with stable
  identifiers and labels, and two presentation levels (Simple, Professional), with parsing that rejects unknown
  values.
- **FR-005**: The model MUST hold the current workspace and level as view state; changing them MUST notify view-state
  listeners once per real change and MUST NOT change the published revision or song.
- **FR-006**: The command dispatcher MUST register commands by unique identifier with a label and flags (needs a song,
  changes the song) and an optional enabled check.
- **FR-007**: Dispatch MUST refuse, without calling the handler: unknown commands (`shell.command.unknown`), disabled
  commands (`shell.command.disabled`), song-changing commands while the song is read-only (`shell.command.read_only`),
  commands that need a song when none is published (`shell.command.no_song`), and commands whose caller-supplied
  revision differs from the current one (`shell.command.stale`).
- **FR-008**: Dispatch MUST record the command identifier, the source (menu, shortcut, button, command search,
  script), the revision at dispatch and the outcome in a bounded log (latest 256 entries).
- **FR-009**: The studio window MUST create one shared model and dispatcher, publish the document's revision token on
  every document change in both legacy and attached modes, and route the existing Undo and Redo commands through the
  dispatcher, preserving their keys, menus and behaviour.
- **FR-010**: The model and dispatcher MUST be usable without the GUI toolkit and without network access (Qt-free
  core), so they can be checked in the core-only build.

### Non-Goals

- No new workspace UI (MG-393..MG-395), no change to how songs are stored or committed (MG-327 path unchanged), no
  revision graph (MG-377+), no command search UI (later feature).
- No change to existing menus, keys or panels in the classic studio.

### Key Entities

- **Song view**: revision identifier, publish serial, reference to the owner's song, read-only flag.
- **Workspace view**: name, workspace, last revision and serial read.
- **View state**: current workspace, current level, view-state serial.
- **Command**: identifier, label, needs-song flag, changes-song flag, enabled check, handler.
- **Dispatch record**: identifier, source, revision at dispatch, outcome code.

### Data ownership

The song, plan, locks, versions and decisions belong to the studio document / song workspace. The presentation model
owns only view state and references; it is rebuilt from the owner and is never saved in the song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a randomized check of at least 1,000 publish/read sequences over five workspace views, after every
  full read round all five views report the owner's current revision and song (100%).
- **SC-002**: 100% of refused dispatches (five refusal kinds, five sources each) call no handler and return the same
  code for every source.
- **SC-003**: In the studio window, after every document change in legacy and attached modes, the published revision
  equals the document's revision token (100% of checked edits, undo and redo).
- **SC-004**: All existing studio tests that use Undo and Redo pass unchanged.

## Assumptions

- The document's revision token (MG-327) is the revision identifier; legacy mode uses its `legacy-<n>` token.
- Command identifiers reuse the existing action object names (e.g. `actionUndo`) so keyboard map and capability map
  stay valid.
- Read-only means the attached workspace is held by another instance (MG-327 project lock).
