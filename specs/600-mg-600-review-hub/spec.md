# Feature Specification: MG-600 Review hub

**Feature Branch**: `600-mg-600-review-hub` (worked on the agent worktree branch)

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-600 Review hub: Approvals, comparison, roles and history decisions consolidated in a
Review page. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data
ownership and acceptance: All review actions reachable in at most 2 steps from Review; keyboard accessible. Preserve
existing functionality and approved Round 3 decisions."

Lead brief additions (owner decisions 2026-12-02): one Review page absorbs Analyze, History, Compare, Approvals and the
review role views; Ctrl+5 opens Review > History; a panel opened from the Panels tab moves there. The source of truth is
the MG-584 catalogue (`docs/round4/ux/ia-catalogue.json`): 46 items are homed on Review (5 as the page itself, 41 as
contextual parts of it). MG-596 (built in parallel) creates the Review page container; this feature builds the hub's
content as a self-contained part that the page hosts.

**Divergences recorded at specification time**

- The conservative predecessor MG-599 and the page container MG-596 are built in parallel and not yet in main. The hub
  is built and tested on its own and joined to the Review page when MG-596 lands (or the seam is reported).

## Clarifications

### Session 2026-12-02

Answered autonomously with documented, reversible defaults; no owner approval is claimed. No owner blocker found.

- Q: Which section is shown when Review is opened, and is the choice remembered? → A: The last section chosen is kept
  as a per-user view preference (`ui/review/section`); the first time (or with an unknown stored value) Approvals is
  shown. Step counts in FR-003 are measured from any starting section, since every section is one step away.
- Q: What do the Approvals actions do with no row selected or no song workspace? → A: They are disabled; the
  description says "Choose an item in the inbox first" or "Open a song workspace first". Nothing is decided.
- Q: What happens when a section or action hidden at the Simple level is asked for explicitly (Ctrl+5, a palette
  entry)? → A: That section is shown (revealed until the level changes again); the level filter never blocks an
  explicit request and never hides data.
- Q: Who owns a hosted view widget after it is moved into the hub? → A: The hub's section holds it (Qt parent) while it
  is shown there; another host (the Panels tab) may take it; the view's data stays with its own services. Destroying
  the window destroys the views as before.
- Q: How are action letter keys chosen and kept unambiguous? → A: Each action has one fixed letter in the Qt-free
  table, unique within its section and shown in its text as "[L] Label"; a core check refuses duplicates and sections
  with more than 26 actions. Letters act only while the section's action bar has focus, so they never clash with menu
  mnemonics.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Decide a waiting proposal from one place (Priority: P1)

A composer has AI proposals waiting. They open Review and see the decisions waiting first: the approval inbox. They pick
an item and approve, reject or compare it without opening any other window or menu.

**Why this priority**: Approving or rejecting stored proposals is the primary review task (catalogue: Approvals is a
primary, every-session item); today it hides as a tab inside the AI composer dock.

**Independent Test**: Open Review on a song with a waiting proposal; the approval inbox is the first section shown and
its Approve, Reject and Compare controls are visible after at most one step.

**Acceptance Scenarios**:

1. **Given** Review is opened, **When** nothing else is chosen, **Then** the Approvals section is shown with its
   Approve, Reject, Compare and Refresh actions.
2. **Given** no song workspace is open, **When** Review is opened, **Then** each section says in words what to open
   first and no action pretends to work.

### User Story 2 - Compare candidates, look at alternatives and check quality (Priority: P1)

A reviewer moves from the inbox to Compare (candidates, differences, side by side, A/B, metrics, notes, preferences,
revision requests, ranking, promote, candidate decisions), to Alternatives (variations, variant generation, make
variations) and to Analysis (summary, quality, evaluation) with one step each, and reaches any view or command of those
sections with a second step.

**Why this priority**: Compare and quality are primary review tasks; today they are a separate dock and two workspaces.

**Independent Test**: For every catalogue item homed on Review, perform the documented steps from a freshly opened
Review and check that its view or control is shown, counting at most 2 steps.

**Acceptance Scenarios**:

1. **Given** Review is open, **When** the person chooses Compare and then Side by side, **Then** the side-by-side view
   is shown (2 steps).
2. **Given** Review is open, **When** the person chooses Compare and then Promote candidate, **Then** the existing
   promote command runs with its own choice and confirmation (2 steps to the command).

### User Story 3 - History and versions in Review, Ctrl+5 still works (Priority: P2)

A composer wants to go back to an earlier version, back up, switch or merge a branch, search history or compare two
versions on the timeline. They press Ctrl+5 (as before) and land in Review > History, where all of these commands are
one step away.

**Why this priority**: Owner decision; keeps a Round 3 shortcut working after the History workspace becomes a section.

**Independent Test**: Ctrl+5 on the joined page (or the hub's History request) shows the History section with its
commands visible.

**Acceptance Scenarios**:

1. **Given** any page is current, **When** Ctrl+5 is pressed, **Then** Review is shown with History as the section.
2. **Given** History is shown, **When** Restore version is chosen, **Then** the existing restore command runs (with
   its own choice and confirmation; nothing is restored without them).

### User Story 4 - Role findings in Review (Priority: P2)

A reviewer reads what the AI roles found: review coverage, findings, conflicts and results, one step from the AI
findings section.

**Independent Test**: Choosing AI findings then Conflicts shows the conflicts view of the role views.

### User Story 5 - Keyboard and screen reader only (Priority: P1)

A person who uses only the keyboard reaches every section with Alt+1..Alt+7 and every action of the current section
with its letter key while the section's action bar has focus; every section, view and action has an accessible name
and description; nothing depends on colour alone.

**Independent Test**: Drive every catalogue item's steps with key presses only (zero pointer events) and check that
each section, view and action has an accessible name.

### Edge Cases

- A view was moved to the Panels tab (MG-597 moves a panel where it is opened): its section shows "Shown in the Panels
  tab" with a "Show here" action that brings it back; the view keeps its state either way.
- A view does not exist in this build or window (for example a role view without a song workspace): the section says
  so in words; its view action is disabled with the reason as its description.
- A command is disabled in the window (for example Restore version with no song): the hub's button is disabled too and
  says why through the command's own state; the hub never runs a disabled command.
- A song is read-only or another song is opened: the hub shows whatever the existing views show; it holds no copy of
  the song.
- The level is Simple (MG-602): sections and actions outside the Simple set are hidden from view only; asking for a
  hidden section explicitly (Ctrl+5 for History) shows it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Review MUST contain seven sections, in this order and with these keys: Approvals (Alt+1), Proposals
  (Alt+2), Compare (Alt+3), Alternatives (Alt+4), Analysis (Alt+5), AI findings (Alt+6), History (Alt+7).
- **FR-002**: Every one of the 46 catalogue items homed on Review MUST map to exactly one section and either a view of
  that section, an action of that section, or (dialogs) the action or view that opens it.
- **FR-003**: Every view and every action MUST be shown after at most 2 steps from a freshly opened Review, where a
  step is one activation (click or key command) that changes what is shown: choosing a section is step 1, choosing a
  view or running a command of the section is step 2. Dialogs count as reached when their opening control is shown.
- **FR-004**: Section actions that correspond to existing commands MUST run those commands (same enabled state, same
  confirmations); the hub MUST NOT re-implement or bypass any decision, version, backup or promote logic.
- **FR-005**: Approvals actions (Approve, Reject, Compare, Refresh) MUST act through the existing approval inbox
  (person-only durable decisions, lock and stale checks unchanged).
- **FR-006**: The hub MUST host the existing view widgets (approval inbox, workbench, proposal details, compare dock,
  variations, variant generation, analysis summary, quality, evaluation, role views, history page, timeline
  comparison) by moving them into its sections; it MUST NOT create second live copies of a panel.
- **FR-007**: When a hosted view is taken elsewhere (Panels tab), its section MUST say so and offer "Show here", which
  moves it back without losing its state.
- **FR-008**: Opening Review > History MUST be available as one request (used by Ctrl+5 when the hub is joined to the
  page).
- **FR-009**: Keyboard: Alt+1..Alt+7 choose a section and move focus to its action bar; a letter key (shown in the
  action's text) runs the action while the action bar has focus; Tab reaches every control; every section, view and
  action has an accessible name and description.
- **FR-010**: The hub MUST NOT change music, revision, selection, locks or transport by being shown or by switching
  sections, and MUST NOT contact any provider.
- **FR-011**: The hub MUST expose a level filter (Simple / Professional) that hides or shows sections, views and
  actions only (used by MG-602).
- **FR-012**: The last section chosen MUST be kept as a per-user view preference; Approvals is the first-time default.

### Non-functional requirements

- **NFR-001**: The section and action table is Qt-free and checked in every preset including core-only.
- **NFR-002**: A test reads the catalogue and checks FR-002 and FR-003 against the live hub in a real studio window.
- **NFR-003**: Colours come from the existing theme palette; text states are in words.

### Key Entities

- **Review section**: id, label, key, purpose, catalogue items, views, actions.
- **Review view**: id, label, catalogue item, the hosted widget (moved in, not owned as data).
- **Review action**: id, label, letter key, kind (command, view, inbox), the command object name or view it targets,
  catalogue item.

### Non-goals

- Creating the Review page container, page tabs or the Panels tab (MG-596, MG-597).
- Changing how approvals, comparison, versions or role views work inside.
- Removing the Analyze and History workspaces from the classic shell (the classic shell is unchanged).

## Success Criteria *(mandatory)*

- **SC-001**: 46 of 46 Review items are reachable in at most 2 steps, checked by test.
- **SC-002**: Every step of SC-001 can be done by keyboard only, with 0 pointer events.
- **SC-003**: Showing Review and switching through all sections leaves the song revision and selection unchanged.
- **SC-004**: 100% of sections, views and actions have an accessible name and description.

## Assumptions

- Selecting the item to act on inside a view (for example a row of the inbox) chooses the target, not a navigation
  step; it is not counted.
- Panel-internal confirmations (Reset choices, Send again, the promote confirmation, the evaluation export file dialog)
  are part of the action that opens them.
- Until MG-596 lands the hub is a widget built and tested on its own; the join is a small seam (`ReviewHubWiring`).
