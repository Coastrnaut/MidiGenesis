# Feature Specification: MG-586 Start screen

**Feature Branch**: `586-mg-586-start-screen` (worked on the agent worktree branch)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-586 Start screen: First screen offers Compose with AI (recommended), Compose offline and
Open recent, with the connection state shown. Define prioritized user journeys, functional and nonfunctional
requirements, non-goals, error states, data ownership and acceptance: New user reaches a composing state in at most 3
actions; keyboard and screen-reader accessible. Preserve existing functionality and approved Round 3 decisions."

Lead brief additions: Studio 2.0 shell; Compose with AI routes to the connection flow through a seam that MG-587
(Claude connect) and MG-589 (local detection), built in parallel, plug into; tests stub it with clearly labelled mocks;
the screen appears on launch when no song is open; "don't show again" is remembered per user; it uses the MG-403 theme
tokens and the MG-585 online-offer policy.

**Divergences recorded at specification time**

- The ledger binder does not know Round 4 IDs yet (MG-582 runs in parallel); this directory was created by the specify
  workflow with the plan's number and slug.
- MG-585 is not yet recorded by the lead; this feature builds on its policy in the same branch.

## Clarifications

### Session 2026-12-01

Answered autonomously with documented, reversible defaults; no owner approval is claimed.

- Q: Is the start screen a page inside the shell or a separate window over it? → A: A window-modal dialog over the
  Studio 2.0 window. It is independent of the shell's page layout (MG-584 reorganises tabs in parallel), gets standard
  dialog focus handling and Escape, and closes into the shell's Compose workspace.
- Q: How does Compose with AI reach the connection flows built by MG-587/589? → A: Through a connection-flow interface
  registered on the studio shell; the start screen asks it to run and receives connected, cancelled or failed (with a
  fallback reason). With nothing registered the default reports "not available in this build" (not_configured
  fallback), never a fake connection. Tests register labelled mock flows.
- Q: Where are the recent songs kept and how many? → A: Per-user setting `ui/startScreen/recent`, at most 8 entries,
  newest first, one location per line; updated whenever a song workspace is attached or a project file is opened.
- Q: Where is "don't show again" kept and how does the person get the screen back? → A: Per-user setting
  `ui/startScreen/dontShowAgain` (`true`/`false`; anything else reads as `false`); File > Start screen... reopens the
  screen at any time.
- Q: What does Escape (or Close) do? → A: Closes the screen without recording any choice: the Compose workspace stays
  current, the online offer stays pending (contact refused), nothing is announced.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new person starts composing with AI in at most 3 actions (Priority: P1)

A person opens the studio for the first time with no song open. A start screen offers three choices: Compose with AI
(marked recommended, focused first), Compose offline, and Open recent. It shows the connection state in words. Choosing
Compose with AI opens the connection flow; once it reports connected, the person lands in the Compose workspace with the
song description ready for typing.

**Why this priority**: This is the owner's AI-first entry point and the plan's acceptance.

**Independent Test**: With a mocked connection flow that connects on one confirm, drive the screen by keyboard only and
count the person's actions from launch to the composing state; the count is at most 3.

**Acceptance Scenarios**:

1. **Given** no song is open and no "don't show again", **When** the studio starts, **Then** the start screen appears
   with Compose with AI focused and labelled "recommended".
2. **Given** the start screen, **When** the person activates Compose with AI, **Then** the registered connection flow
   starts; nothing is contacted before the flow (and the MG-585 policy) allow it.
3. **Given** the connection flow reports connected (mock: one confirm), **When** it returns, **Then** the start screen
   closes, the Compose workspace is shown, the description field has focus, the connection state reads connected, and
   the number of actions taken is at most 3.

---

### User Story 2 - Compose offline in one action (Priority: P1)

The person chooses Compose offline. The start screen closes, the Compose workspace opens with the description focused,
and the studio announces that it composes offline (MG-585 announcement).

**Why this priority**: Offline must stay equally reachable (Round 4 design principle).

**Independent Test**: One keyboard action from the start screen reaches the composing state; the announcement is shown.

**Acceptance Scenarios**:

1. **Given** the start screen, **When** the person activates Compose offline, **Then** the composing state is reached in
   1 action, the offline announcement is shown, and no provider is contacted.
2. **Given** the connection flow fails or reports that nothing is configured, **When** it returns, **Then** the start
   screen stays open, shows the announced fallback in words, and Compose offline stays one action away.

---

### User Story 3 - Open a recent song (Priority: P2)

The start screen lists up to 8 recently opened songs (song workspaces and project files), newest first. Choosing one
opens it; a missing entry is shown as missing and cannot be opened.

**Why this priority**: Returning users need their work in one step.

**Independent Test**: With a seeded recent list, open one entry by keyboard; the song is open and the start screen
closed; a missing entry reports why.

**Acceptance Scenarios**:

1. **Given** recent entries, **When** the person selects one and activates Open, **Then** that song opens and the start
   screen closes.
2. **Given** no recent entries, **When** the screen is shown, **Then** Open recent says there are none (not an empty
   unlabeled list).
3. **Given** an entry whose folder or file no longer exists, **When** it is selected, **Then** Open is unavailable and
   the entry says it is missing.

---

### User Story 4 - Accessible and remembered (Priority: P2)

Every control is reachable with Tab/Shift+Tab and arrow keys, has an accessible name and description, the recommended
choice is said in words (not only by colour), the connection state is a readable label, and Escape closes the screen
without changing anything. A "Don't show this again" check box hides the screen on later launches for this user; File > Start
screen... brings it back.

**Why this priority**: Accessibility is mandatory (Round 3 rules); the remembered choice prevents nagging.

**Independent Test**: Keyboard-only traversal covers all controls; every control has a non-empty accessible name; with
"don't show again" stored the screen does not appear on launch and the menu command still opens it.

**Acceptance Scenarios**:

1. **Given** the start screen, **When** focus moves by Tab, **Then** it visits Compose with AI, Compose offline, the
   recent list, Open, Don't show again and Close in that order.
2. **Given** "don't show again" was ticked and the screen closed, **When** the studio starts again with no song,
   **Then** the screen does not appear; File > Start screen... opens it.
3. **Given** any theme (light, dark, high contrast), **When** the screen is shown, **Then** its colours come from the
   theme palette (no fixed colours) and the recommended marker is text.

### Edge Cases

- A song is open at launch (`--workspace` or a recovered session): the start screen does not appear.
- Smoke runs (`--smoke-test`): the screen does not appear; `--smoke-offer-pending` shows it with the offer pending and
  never accepts.
- No connection flow is registered (MG-587/589 not merged yet): Compose with AI reports "AI connection is not available
  in this build" through the not_configured fallback announcement; offline stays one action away.
- The connection flow is cancelled by the person: the screen stays, nothing is announced as a failure, nothing changes.
- The stored "don't show again" value is damaged: treated as not set (screen shown).
- The recent list in settings is damaged or holds more than 8 entries: invalid lines dropped, list truncated to 8.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On launch, when no song is open and "don't show again" is not set, the studio MUST show the start screen
  (Studio 2.0 shell only; the classic shell is unchanged).
- **FR-002**: The start screen MUST offer, in this order: Compose with AI (recommended, default focus), Compose offline,
  Open recent; and MUST show the connection state in words.
- **FR-003**: Compose with AI MUST start the registered connection flow through a replaceable interface; the screen
  itself MUST contact nothing. A connected result MUST bring the person to the composing state.
- **FR-004**: Compose offline MUST reach the composing state in one action and show the MG-585 offline announcement.
- **FR-005**: The composing state is defined as: start screen closed, Compose workspace current, song description
  field focused.
- **FR-006**: A new person MUST reach the composing state in at most 3 actions on both the AI path (with a connection
  flow that needs one confirm) and the offline path; a test MUST count the actions.
- **FR-007**: Open recent MUST list up to 8 entries newest first, open the selected one, and mark missing ones.
- **FR-008**: "Don't show this again" MUST be stored per user (`ui/startScreen/dontShowAgain`) and respected on later
  launches; File > Start screen... MUST reopen the screen at any time.
- **FR-008a**: Escape or Close MUST close the screen without recording a choice; the offer stays pending.
- **FR-007a**: The recent list MUST be stored per user (`ui/startScreen/recent`, at most 8, newest first) and updated
  whenever a song workspace is attached or a project file is opened.
- **FR-009**: Every control MUST be keyboard reachable, have an accessible name and description, and the recommended
  marker and connection state MUST be conveyed as text.
- **FR-010**: Colours MUST come from the MG-403 token palette (no fixed colours or style sheets with colours).
- **FR-011**: The person's offer answer MUST be recorded through the MG-585 store only on an explicit choice (AI
  connected -> `ai`; Compose offline -> `offline`).
- **FR-012**: Existing first-run behaviour (MG-539 description focus), the quick-start wizard (MG-448) and the classic
  shell MUST keep working.

### Key Entities

- **Start screen state**: shown or hidden, last choice, connection state text, announcement text.
- **Recent song entry**: location (folder or project file), display name, last opened time, exists flag.
- **Connection outcome**: connected (with provider display name and whether consent was recorded), cancelled, or failed
  with a fallback reason.
- **Per-user preferences**: don't show again, recent list (no song content, no keys).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A new person reaches the composing state in at most 3 actions (AI path, mock connection with one confirm)
  and in 1 action (offline path), counted by an automated keyboard-only test.
- **SC-002**: 100% of start screen controls have non-empty accessible names and are reachable by keyboard.
- **SC-003**: With "don't show again" stored, the start screen appears on 0 of the tested launches; without it and with
  no song open, on every tested launch.
- **SC-004**: The start screen opens 0 outbound connections (MG-585 pre-acceptance probe with the screen shown).
- **SC-005**: Existing first-run, quick-start and shell tests pass unchanged.

## Assumptions

- The connection flows (MG-587 Claude key paste, MG-589 local detection) implement the seam interface defined here;
  until they are merged the default is "not available" (honest, no fake connection). Tests use labelled mock flows.
- "Action" = one discrete person input that changes focus target or activates a control (a key press like Enter/Space,
  or a click); Tab focus moves are counted as actions too for the measurement, which is stricter.
- The recent list is new (the studio had none); it records locations the person opened from now on.
- Song locations are shown with their folder or file name; full paths appear only as the accessible description and
  tooltip on this computer and are never sent anywhere.

## Non-goals

- Implementing the Claude key paste, local server detection, status bar, or key management (MG-587..591).
- Templates, tutorials or the AI song flow (later Round 4 features).
- Changing the Compose page or the quick-start wizard.
