# Feature Specification: MG-465 Composer accessibility

**Feature Branch**: `worktree-agent-a417727c7a80cfd3a` (spec directory `465-mg-465-composer-accessibility`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-465 Composer accessibility: Keyboard reachable prompt, approval, progress and error
controls. Acceptance: Narrator-compatible names and actionable status; no color-only decisions."

**Design basis**: autocreator.md section 4 ("Use Qt accessible names, keyboard navigation, screen-reader equivalent ...,
visible focus, contrast ...; Error banners specify what is safe, what remains unsaved and what to do"), section 3 (WCAG
2.2 and Qt accessible QWidget applications). Builds on MG-527 keyboard action map, MG-528 focus traversal (F6 panes),
MG-529 accessible naming scan, MG-532 non-colour cues, MG-537 accessible alerts and MG-541 accessibility gate, and on
the composer panels of MG-447..MG-464.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker; the Narrator walkthrough itself stays owner-pending (MG-540).

- Q: Where do the not-yet-placed composer panels go? → A: As tabs of the existing AI composer dock (`composerTabs`),
  reachable through View > Panels > Composer session and the tab bar (Ctrl+Tab), not as new View-menu commands; this keeps
  the MG-527 keyboard table unchanged. Panels that need a song workspace are created when the tab is shown with a
  workspace open; until then the tab says what to open.
- Q: Which session do session-bound panels (run policy, session controls, next action, variants) show? → A: The most
  recently created song session that is not completed or cancelled; none → the panel states that no session exists.
- Q: How are outcomes announced? → A: Through the studio's MG-537 alert center: results polite, refusals and errors
  assertive; offline fallback, cost view refresh errors and approval decisions are posted.
- Q: How is "no colour-only decision" demonstrated? → A: Row and status texts of the decision panels contain the state in
  words (blocked, waiting, stale, unknown), and the MG-532/MG-541 cue audit stays clean.
- Q: What are menu-bar access keys? → A: The live menu bar's mnemonic letters (currently F, E, G, T, N, V, H); composer
  labels, buttons and check boxes that used one of them get another letter of their caption.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every composer control reachable by keyboard (Priority: P1)

A musician who does not use a mouse opens the AI composer with the keyboard (View menu, or F6 to the composer pane),
moves between its tabs with the keyboard, writes the song brief (prompt), reviews and approves or rejects proposals,
watches progress and handles errors (offline fallback, budget view, next action) without a mouse. Every control of these
four kinds - prompt, approval, progress, error - is in the Tab order of its tab, has a visible focus and can be operated
with the keyboard.

**Why this priority**: The scope of the feature.

**Independent Test**: In the Studio 2.0 window, open the composer dock, visit every composer tab with Ctrl+Tab /
Ctrl+PageDown on the tab bar, and for each catalogued control: it exists, is enabled or explains why not, takes Tab
focus, and Tab moves on (no trap).

### User Story 2 - Narrator-compatible names (Priority: P1)

Every composer control exposes a spoken name that says what it does (not just "button"), lists and tables have names
and headings, and labels expose their live text. The MG-529 naming scan reports no defect on any composer tab.

**Independent Test**: Run the naming scan on each raised composer tab: zero defects.

### User Story 3 - Actionable status, announced without moving focus (Priority: P1)

After an action in the composer (approve, reject, continue offline, refused choice, provider pause, budget limit), the
status text says what happened and what the person can do next, and the outcome reaches assistive technology through
the studio's alert center (polite for results, assertive for errors) without moving keyboard focus.

**Independent Test**: Perform a choice and a refused choice in the composer panels; the alert history holds one polite
and one assertive entry with the status text; focus stays where it was; each status text contains a next step.

### User Story 4 - No colour-only decisions (Priority: P2)

Approval states, blocked offers, stale proposals, unknown costs and errors are stated in words (and icons where present);
nothing that requires a decision is distinguished by colour alone.

**Independent Test**: The texts of approval rows, offers and cost rows name their state; the MG-532 cue audit stays
clean.

### Edge Cases

- No song workspace open: composer tabs explain that and still have names; nothing is focus-trapped.
- Disabled buttons (nothing selected) say in their description what enables them.
- Panels created later (after the workspace opens) get the same names and order.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A catalogue MUST list every composer control by kind (prompt, approval, progress, error), its tab and the
  keyboard route to it.
- **FR-002**: Every catalogued control MUST exist in the Studio 2.0 composer dock, take Tab focus (or be a read-only
  status label exposed by name) and not trap focus.
- **FR-003**: The MG-529 naming scan MUST report no defect on any composer tab.
- **FR-004**: Composer outcomes (decisions, offline choices, refusals) MUST be posted to the studio alert center with the
  status text, polite for results and assertive for refusals and errors, without moving focus.
- **FR-005**: Every composer status text after an action MUST state the outcome and a next step (or that nothing changed).
- **FR-006**: Decision-relevant states MUST be stated in text in the rows themselves.
- **FR-007**: The composer panels of MG-447..MG-461 that exist but were not yet placed in the Studio 2.0 shell (brief,
  templates, prompt history, plan card, plan editor, region instructions, approval inbox, proposal detail, inline
  correction, variants, run policy, session controls, next action) MUST be reachable as AI composer tabs by keyboard;
  panels that need an open song workspace say so until one is open.
- **FR-008**: No access key (Alt+letter mnemonic) of a composer control MUST equal an access key of the menu bar, and access
  keys MUST be unique within each composer tab.

### Key Entities

- **Composer control entry**: tab id, object name, kind, keyboard route, purpose.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of catalogued composer controls are found, named and Tab-reachable in the live window.
- **SC-002**: 0 naming defects across all composer tabs.
- **SC-003**: Each tested composer action produces exactly one alert of the right level, and focus does not move.
- **SC-004**: 0 decision states distinguished only by colour in the tested panels.
- **SC-005**: 0 composer access keys equal a menu-bar access key; 0 duplicates within a tab.

## Assumptions

- Automated checks are not a Narrator walkthrough; the owner walkthrough (MG-540) stays separate.
- Composer panels from MG-447..461 that are merged are placed as composer tabs; any not merged are listed as divergence.

## Non-goals

- Screen-reader user research, new themes, changing the panels' behaviour beyond names, status texts and placement.
