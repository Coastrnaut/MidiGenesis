# Feature Specification: MG-599 Panel help and empty states

**Feature Branch**: `599-mg-599-panel-help-and-empty-states`

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-599 Panel help and empty states: Every panel shows its purpose, when to use it and a guided empty state with the next action. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Catalogue-driven text; no panel without help; checked by a test. Preserve existing functionality and approved Round 3 decisions. Help line or button drawn from docs/round4/ux/ia-catalogue.json (no duplicated text); guided empty states (what it is for, why it is empty, one primary action; MG-583 R4-D19/R4-D20); a test fails on any panel without help or with text differing from the catalogue. Shared component PanelHelpHeader for MG-596/597 Panels-tab anchors."

**Dependency and divergence**: Sequenced after MG-598 (command palette, same agent, committed first; this feature
reuses its embedded catalogue model). MG-596/597 (Studio pages and Panels tab) run in parallel and will show the same
help line on their Panels-tab anchors; this feature owns the shared help component and documents its interface for
them. MG-605 (panel reference) is not built; the help button offers a seam for it.

## Clarifications

### Session 2026-12-02

Autonomous run (worktree agent rules): recommended defaults recorded as reversible assumptions, not owner approvals. No
owner blocker.

- Q: Where does the help line sit so that existing layouts and tests keep working? → A: In a strip reserved at the top of each dock's scroll area (outside the scrolled panel); the dock keeps its scroll area and the panel inside it, so object names, saved layouts and the MG-402/MG-534 structure are unchanged.
- Q: What does the help button do before the panel reference (MG-605) exists? → A: It shows the panel's catalogue help (and the current tab's) as a "What's this" popup and emits a help request with the catalogue id; MG-605 can connect to the request later.
- Q: Which empty conditions are detected? → A: Three: no song workspace open (workspace-hosted tabs, Roles, Compare, approvals and other session panels), no notes in the song (note, chord, track, quality, evaluation, lane and mixer panels), and panel-specific (no stored songs in the Library). Status panels (Jobs, Notifications) and catalogue panels that always have content (Generators, Sound, Instrument browser, AI setup) are classified "never empty" with a recorded reason.
- Q: Which action does a "no song" empty state offer? → A: One: "New song..." (the existing New song command; Compose offline path) when the shell has it, else "Open..."; "no notes" offers "Compose..." (the existing composition wizard command). The button mirrors the command's availability.
- Q: Is anything remembered (dismissed help, collapsed state)? → A: No. The help line is always shown and nothing is stored; first-use tips are out of scope (R4-D19).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every panel says what it is for (Priority: P1)

A person opens any panel (a dock or a tab inside a dock) and sees, at its top, one line saying what the panel is for
and when it is needed, with a help button beside it. Tabbed panels also show the line for the current tab, which
changes as the person moves between tabs.

**Why this priority**: The owner asked that every panel state its purpose (Round 4 mission); MG-583 decision R4-D19.

**Independent Test**: For every panel of both shells, the help line exists and its text equals the catalogue help
text of that panel; for every tab, selecting it shows its catalogue help.

**Acceptance Scenarios**:

1. **Given** the Tracks panel, **When** it is shown, **Then** its top line reads exactly the catalogue help for Tracks.
2. **Given** the AI composer panel on its Approvals tab, **When** the person switches to the Brief tab, **Then** the
   tab line changes to the catalogue help for Brief.
3. **Given** a help button, **When** it is pressed (keyboard or mouse), **Then** the panel's help is shown and the
   help request names the panel's catalogue entry (for the future panel reference).

---

### User Story 2 - An empty panel explains itself and offers the next step (Priority: P1)

A person opens a panel that has nothing to show yet (no song open, no notes, nothing running). The panel says what it
is for, why it is empty right now, and offers at most one primary action that leads out of the empty state.

**Why this priority**: MG-583 decision R4-D20 (NN/g and VS Code welcome-view guidance).

**Independent Test**: In a fresh studio with no song, every panel whose empty rule applies shows its reason and at
most one primary action; after a song with notes is loaded, the "no notes" empty states disappear.

**Acceptance Scenarios**:

1. **Given** no song workspace is open, **When** the person opens Approvals, **Then** the panel says it needs an open
   song and offers one action to start or open a song.
2. **Given** a song with notes, **When** the Tracks panel is shown, **Then** no empty state is shown.
3. **Given** an empty state whose action is unavailable now, **When** it is shown, **Then** its button is disabled and
   says why (tooltip and spoken description).

---

### User Story 3 - Help can never drift from the catalogue (Priority: P1)

A maintainer adds a panel or edits a help text; an automated check fails if a panel has no help, if its help differs
from the catalogue, or if a catalogued panel has no empty-state classification.

**Independent Test**: The check reads the catalogue file from the source tree and inspects the running window of both
shells.

**Acceptance Scenarios**:

1. **Given** the shipped catalogue, **When** the check runs, **Then** 0 panels lack help and 0 texts differ.
2. **Given** a new dock without a catalogue entry, **When** the check runs, **Then** it fails naming that dock.

---

### User Story 4 - Other features reuse the same help component (Priority: P2)

MG-596/597 place panels on Studio pages and anchor them in the Panels tab; they show the same help line by creating the
shared component with a catalogue id, never by copying text.

**Independent Test**: Creating the component with a catalogue id shows that item's help; an unknown id shows no text
and reports itself as unknown.

### Edge Cases

- A panel that is not placed in the window yet (catalogue says not reachable today) is skipped by the window check
  and reported; once placed it must carry help.
- Consolidated old docks of the Studio 2.0 shell that only hold a "moved to" placeholder are not panels.
- Tabs built dynamically (Roles views rebuilt per song, workspace-hosted tabs) still show the right tab help after a
  rebuild.
- In the classic shell a catalogued tab may live as its own dock (AI setup is the Models dock); its help is the
  catalogue owner's help.
- The catalogue cannot be read: no help line is shown and the check fails (no invented text).
- Empty-state reasons and action labels are short status text, not catalogue text; the purpose line always comes from
  the catalogue.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every panel (dock, and every tab of a tabbed dock) of both shells shows a help line at its top with the
  catalogue help text of its catalogue owner, verbatim, and a help button.
- **FR-002**: Tabbed panels show the panel's line and a second line for the current tab, updated on tab change and
  after the tabs are rebuilt.
- **FR-003**: The help button is keyboard reachable, has a spoken name ("Help: <panel>"), shows the help text, and
  emits a help request carrying the catalogue id (seam for MG-605).
- **FR-004**: The help line and button carry screen-reader names and descriptions; text is plain, selectable, wraps
  and does not depend on colour.
- **FR-005**: Every catalogued panel has exactly one empty-state classification: an empty rule (no song workspace, no
  notes, or a panel-specific condition) with a reason and at most one primary action, or "never empty" with the reason
  recorded.
- **FR-006**: When a rule applies, the panel shows its purpose (catalogue), why it is empty (the rule's reason) and at
  most one primary action that runs an existing command; the action is disabled with its reason when that command is
  unavailable. The empty state disappears when the condition no longer holds.
- **FR-007**: An automated check fails, in both shells, on a dock without help, on help text differing from the
  catalogue file in the source tree, on a tab whose help differs, and on a catalogued panel without classification.
- **FR-008**: The help component is reusable by other features with only a catalogue id.
- **FR-009**: Showing help or an empty state stores nothing, contacts nothing and changes no song state; the primary
  action only runs a command the person could already run from a menu.

### Non-functional requirements

- **NFR-001**: No help text is written in code; it comes from the embedded catalogue (single source).
- **NFR-002**: Existing panel layouts, object names and saved layouts keep working (each dock still holds its scroll
  area with its panel inside, MG-402/MG-534).
- **NFR-003**: Qt-free core unchanged except for reading the catalogue (MG-598 model).

### Non-goals

- The panel reference documentation (MG-605), first-use tips, onboarding tours, moving panels (MG-596/597).

### Key Entities

- **Help header**: catalogue id, panel name, help text, optional current-tab id and help, help button, optional empty
  state (reason, action label, action command).
- **Empty-state rule**: catalogue panel id, condition (no workspace, no notes, panel-specific), reason text, primary
  command id (optional), or "never empty" with justification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the window's panels in both shells show help equal to the catalogue (0 differences).
- **SC-002**: 100% of catalogued panels have an empty-state classification.
- **SC-003**: Every shown empty state has a purpose, a non-empty reason and at most one primary action.
- **SC-004**: Help is reachable with the keyboard alone on every panel.

## Assumptions

- "Purpose and when to use it" is the catalogue `help` text, which MG-584 wrote as one sentence covering both; the
  panel name heads the line.
- Empty-state reasons are short status text owned by this feature (the catalogue has no reason field); they are not
  help text, so no catalogue text is duplicated.
- Research basis: MG-583 decisions R4-D19 and R4-D20 (sources already registered); no new source IDs.
