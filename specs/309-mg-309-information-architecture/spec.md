# Feature Specification: MG-309 Information architecture

**Feature Branch**: `worktree-agent-ac0778c3a71955abc` (spec directory `309-mg-309-information-architecture`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-309 Information architecture: Design Compose/Edit/Arrange/Analyze/History workspaces and common transport. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Every existing capability has discoverable location; no feature orphaned. Preserve existing functionality and approved Round 3 decisions. Include AI-first vs professional presentation levels, a common transport/global header, and a capability map where every existing QAction, QDockWidget and named control in src/gui has a discoverable location, verified by an executable checker (also against the MG-302 inventory JSON when it is merged; recorded divergence: MG-302..308 run concurrently)."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: What format is the capability map, and what does the checker parse? → A: One Markdown file `docs/round3/ux/capability-map.md` with a single table; each row starts with a backticked object name (or `generatorParam_*` family, or `dialog:<id>` for unnamed message boxes); columns: object, kind, current location, workspace, level, discovery path, steps, notes. Human-readable and diffable; the checker is the oracle.
- Q: Which source objects count as "existing capabilities" for the orphan check? → A: Every QAction, QDockWidget and named widget (`setObjectName` literal or known naming-helper literal) in `src/gui/*.cpp`, plus the dynamic family `generatorParam_*`. Unnamed child widgets are covered by their parent panel row; non-literal naming sites the extractor does not know fail the check.
- Q: What are the allowed workspace and level values? → A: Workspace ∈ {Compose, Edit, Arrange, Analyze, History, Global} (Global = header, transport, menus, settings/provider surfaces reachable from every workspace); level ∈ {AI-first, Professional, Both}.
- Q: What is the maximum discovery depth? → A: 3 steps from the default AI-first level for any capability (NN/g progressive disclosure, S381: two levels preferred); steps is an integer 0..3 in the map, 0 meaning always visible.
- Q: How is the MG-302 inventory found and what if its format differs? → A: Any `docs/round3/ux/*inventory*.json`; every string value under a key named `objectName` (recursive) is required to be mapped. Absent → "MG-302 cross-check: skipped (no inventory JSON)"; unreadable → failure. Recorded divergence: MG-302 runs concurrently.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every existing capability has a home (Priority: P1)

A musician who used the current studio (one main window with a timeline, a piano roll and many tabbed docks)
opens the Studio 2.0 design and wants to know where each thing they used today will live. The information
architecture assigns every existing menu action, dock and named control to exactly one primary workspace,
a presentation level and a discovery path (how a user reaches it in at most a stated number of steps).

**Why this priority**: The acceptance for MG-309 is "every existing capability has a discoverable location; no
feature orphaned". Round 3 explicitly forbids removing features by hiding docks.

**Independent Test**: run the capability-map checker; it extracts every action, dock and named control from
the studio source, parses the capability map and fails if any extracted item has no row (orphan), any row
names an item that no longer exists (stale), or any row lacks a workspace, level or discovery path.

**Acceptance Scenarios**:

1. **Given** the current studio source, **When** the checker runs, **Then** it reports 0 orphans, 0 stale rows and 0 incomplete rows.
2. **Given** a capability row is deleted from the map, **When** the checker runs, **Then** it fails and names the orphaned object.
3. **Given** a new control is added to the studio without a map row, **When** the checker runs, **Then** it fails naming that control.
4. **Given** the MG-302 inventory JSON exists in the repository, **When** the checker runs, **Then** every object named in it is also required to be mapped; when it does not exist the checker states that the cross-check was skipped and why.

---

### User Story 2 - Five task workspaces sharing one song (Priority: P1)

A musician moves between composing (describe and generate), editing notes, arranging sections, analyzing and
reviewing history. Each workspace (Compose, Edit, Arrange, Analyze, History) shows the panels needed for its
task while sharing one song, one selection, one history, one transport and one command set.

**Why this priority**: The approved Round 3 layout (AutoCreator section 4) is the frame every later GUI feature
builds on.

**Independent Test**: read the information-architecture document; for each workspace it names purpose,
primary tasks, regions (top, left, centre, right, bottom), default panels, what is shared and what is
workspace-local; the checker verifies all five workspaces and both levels are defined.

**Acceptance Scenarios**:

1. **Given** the IA document, **When** a reviewer looks up any workspace, **Then** it lists purpose, primary tasks, region layout, panels and entry points.
2. **Given** a user switches workspace, **When** they return, **Then** the documented rule says the song, selection, transport position and history are unchanged (no per-workspace copy of the score).

---

### User Story 3 - AI-first and professional levels (Priority: P2)

A newcomer starts in the AI-first level (create song, prompt and settings, preview plan, progress, listen,
review, export). An experienced user switches to the professional level (arrangement timeline above a layered
piano roll, track list left, inspector/composer right, velocity/controller lanes bottom). Advanced views
(generator catalog, evaluation, MGL editor, library, extensions, provider diagnostics) stay reachable from
both levels.

**Why this priority**: The owner approved both modes; progressive disclosure must not orphan advanced features.

**Independent Test**: every capability row states its level (AI-first, Professional or Both); any row marked
Professional-only must still have a discovery path from AI-first (for example the View menu or command
search); the checker enforces this.

**Acceptance Scenarios**:

1. **Given** a capability only visible in the professional level, **When** the user is in the AI-first level, **Then** the map lists a path that reaches it (level switch, View menu or command search) within 3 steps.

---

### User Story 4 - Global header and common transport (Priority: P2)

Whatever workspace is open, the user sees song and version, current durable revision, save state
(saved/saving/failed), draft vs accepted state, provider/task status with actual counts, transport (play,
stop, loop, position), tempo, key and meter.

**Independent Test**: the IA document defines each header element, its source of truth and its states; the
checker verifies the header element list is complete against the required list.

**Acceptance Scenarios**:

1. **Given** an AI task is running, **When** the user looks at the header, **Then** the documented content is the real count of queued/running/waiting tasks, never an invented percentage or time estimate.

### Edge Cases

- A capability appears in two places today (for example provider key handling in both the Models dock and the Provider studio): the map records one primary location and the duplicate as an alias, and flags the duplication for MG-302/MG-303.
- A control is generated dynamically (generator parameter widgets): mapped once as a family row.
- Modal dialogs (consent, extensions, compose wizard, recovery and unsaved-changes prompts) are mapped with the trigger that opens them.
- The MG-302 inventory is not merged yet: the checker skips that cross-check with an explicit message instead of passing silently.
- A naming helper is introduced in the studio source that the extractor does not understand: the extractor fails rather than under-counting.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The IA MUST define exactly five workspaces: Compose, Edit, Arrange, Analyze, History, each with purpose, primary tasks, region layout, default panels and keyboard entry point.
- **FR-002**: The IA MUST define two presentation levels, AI-first (default) and Professional, and state which regions each shows.
- **FR-003**: The IA MUST define a global header and common transport present in every workspace, listing: song/version, durable revision, save state, draft/accepted state, provider/task status, transport, tempo/key/meter.
- **FR-004**: The IA MUST state the shared-state rule: one song, selection, history, transport and command dispatcher across workspaces; no workspace owns a copy of the score.
- **FR-005**: A capability map MUST list every existing menu action, dock, named control, control family and dialog of the current studio with: current location, target workspace, level, discovery path and maximum steps.
- **FR-006**: An executable checker MUST extract actions, docks and named controls from the studio source and fail on orphans, stale rows, duplicates, missing fields, unknown workspace/level values and Professional-only rows without an AI-first path.
- **FR-007**: The checker MUST cross-check the MG-302 inventory JSON when present and report explicitly when it is absent.
- **FR-008**: The checker MUST be registered as a test and have a negative self-test that proves each failure class is detected.
- **FR-009**: Duplicate controls present today MUST be recorded as aliases with a consolidation note, not silently dropped.
- **FR-010**: Every design decision in the IA MUST cite a verified research source (S380..S399) or the approved Round 3 decision it follows.
- **FR-011**: The IA MUST define keyboard entry for every workspace (Ctrl+1..Ctrl+5), for the level switch and for a command search, and each capability's discovery path MUST be achievable by keyboard (existing shortcuts are preserved).
- **FR-012**: Provider, credential, consent and budget surfaces MUST remain reachable from every workspace through the Global surface, but MUST NOT be shown in the default AI-first view; no capability in the map may imply that opening a view contacts a provider.
- **FR-013**: Switching workspace or level MUST NOT change locks, revision, draft/accepted state, selection or transport position; the IA states this as an invariant for later implementation tests.

### Key Entities

- **Workspace**: named task view (Compose, Edit, Arrange, Analyze, History) with regions and default panels.
- **Presentation level**: AI-first or Professional; controls which regions are visible, never which capabilities exist.
- **Capability row**: object name, kind, current location, workspace, level, discovery path, steps, notes.
- **Global header element**: name, source of truth, states.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of extracted studio actions, docks and named controls have a capability row (0 orphans, 0 stale rows).
- **SC-002**: Every capability is reachable from either level in at most 3 steps per its documented path.
- **SC-003**: All 5 workspaces and both levels are defined with all required fields.
- **SC-004**: The negative self-test detects 100% of its seeded defect classes.

## Assumptions

- This feature is a design and its checker; it builds no GUI (implementation is later Round 3 features). The map is not claimed as a usability result.
- Divergence: MG-302 (inventory) and MG-303..308 (task analysis, research) run concurrently; this feature enumerates the studio source itself and leaves explicit "verify against MG-302 inventory when merged" hooks.
- Object names in the source are the stable identity of a capability; unnamed child widgets are covered by their parent panel row and by the MG-302 inventory.
- Step counts are design targets, not measured user performance.
