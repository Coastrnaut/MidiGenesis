# Feature Specification: MG-602 Simple and professional levels

**Feature Branch**: `602-mg-602-simple-and-professional-levels` (worked on the agent worktree branch)

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-602 Simple and professional levels: Simple level shows only the AI flow and core
editing; professional reveals everything; switch anytime. Define prioritized user journeys, functional and
nonfunctional requirements, non-goals, error states, data ownership and acceptance: Level changes view only; no hidden
data; tested per level. Preserve existing functionality and approved Round 3 decisions."

Lead brief additions: build on the existing MG-394 Simple mode and MG-395 level switch; the level changes the view only,
never data and never hidden state; tested per level against the MG-584 catalogue (which items appear at which level).

**Divergences recorded at specification time**

- MG-596/597 (pages and Panels tab) run in parallel; this feature filters what exists in this branch (AI composer and
  Compare tabs, docks, the MG-600 Review hub) and exposes the rule for the pages and the Panels tab.

## Clarifications

### Session 2026-12-02

Answered autonomously with documented, reversible defaults; no owner approval is claimed. No owner blocker found.

- Q: Where is the level stored and what is the default? → A: Unchanged from MG-395/MG-404: the presentation model's
  level (default Simple), saved with the existing view preferences; this feature adds no new stored state.
- Q: Is the rule table generated at build time from the catalogue, or written in the code? → A: Written in the Qt-free
  code (the catalogue is a design document, not shipped) and compared with the catalogue by a core check in both
  directions, so a catalogue change fails CTest until the table is updated.
- Q: Does the level act on docks the person opens at Simple through a menu? → A: No; an explicit request wins and the
  panel stays open; the presenter only closes Professional docks that are open at the moment Simple is chosen, and
  reopens exactly those at Professional.
- Q: What about live items the catalogue does not list (for example the MG-592 Compose with AI tab)? → A: Shown at both
  levels until catalogued; the level only hides what the catalogue puts at Professional.
- Q: Does the level filter the Settings window or the Panels tab? → A: Settings never (MG-601 clarification); the
  Panels tab (MG-597) lists every panel at both levels, as the second way in.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new person sees only what they need (Priority: P1)

A person starting out keeps the Simple level. They see the AI flow (Compose with AI, brief, plan card, run controls,
next step, offline fallback, approvals, the workbench proposals, the candidate list) and core editing (tracks, the
piano roll, transport, quality), and not the specialist panels (MGL plan, generators, energy and motif lanes, role
hand-offs, stage history and so on).

**Why this priority**: The owner wants an AI-first studio that is not overwhelming.

**Independent Test**: At Simple, every catalogued tab, dock and Review hub action is shown exactly when the catalogue
rule puts it at Simple; items the catalogue does not list stay shown.

### User Story 2 - A professional sees everything, switching any time (Priority: P1)

A composer switches to Professional with the header switch or Ctrl+Shift+L from any page and sees everything; they
switch back whenever they like.

**Independent Test**: From every workspace, switch Simple and Professional; at Professional every tab, dock choice,
Review section and action is shown.

### User Story 3 - Switching never changes the song (Priority: P1)

Switching levels never changes the song, its revision, the selection, locks, transport, any setting other than the
level, or the contents and state of any panel; a panel hidden at Simple keeps its state and comes back unchanged.

**Independent Test**: Record the revision, the tab widgets and a panel's content; switch levels several times;
everything is identical.

### User Story 4 - Nothing is only reachable at Professional (Priority: P2)

Every item hidden at Simple keeps a second way in (Panels tab group, a menu, the command palette or Settings), and an
explicit request (for example a menu command) still opens a Professional panel at Simple.

**Independent Test**: For every catalogue item hidden at Simple, it has a Panels group, a menu route, a palette or a
Settings home; opening a Professional panel by its command at Simple shows it.

### Edge Cases

- A Professional panel the person opened is open when they choose Simple: it is closed and remembered, and reopened when
  they go back to Professional.
- The current tab of a tab group becomes hidden at Simple: the first shown tab becomes current (view only).
- The classic shell has no level switch: nothing changes there.
- A live panel the catalogue does not list (a later feature): shown at both levels until it is catalogued.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The level rule MUST come from the catalogue: an item is shown at Simple when it is primary, used by new
  users, homed in Settings, or one of the documented overrides (the level switch itself; the MG-395 Simple Arrange
  sound preview); everything else is Professional; Professional shows everything.
- **FR-002**: At Simple, AI composer and Compare tabs and docks that the rule puts at Professional MUST be hidden; the
  MG-600 Review hub sections and actions MUST follow the same rule.
- **FR-003**: Switching MUST be possible at any time from any page with the existing header switch and Ctrl+Shift+L.
- **FR-004**: Switching MUST change the view only: no change to the song, revision, selection, locks, transport, panel
  contents or any setting except the stored level and view layout preferences.
- **FR-005**: Docks closed because Simple was chosen MUST reopen when Professional is chosen again.
- **FR-006**: Every item hidden at Simple MUST keep a second way in; explicit requests still open Professional panels.
- **FR-007**: The default MG-395 Simple layouts MUST only contain items the rule shows at Simple.
- **FR-008**: The run-time rule table MUST equal the rule applied to the catalogue (checked in both directions).

### Non-functional requirements

- **NFR-001**: The rule and its table are Qt-free and checked in every preset.
- **NFR-002**: No network contact; no timing claims.

### Key Entities

- **Item facts**: catalogue id, primary, used by new users, home type.
- **Override**: catalogue id, level, reason.

### Non-goals

- Changing the MG-395 default layouts or the MG-394 Simple Compose page.
- Hiding settings at Simple.
- A third level or per-panel user overrides.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of catalogued live tabs and Review hub actions match the rule at each level in the test.
- **SC-002**: Revision, tab widgets and panel contents identical before and after 10 level switches across all pages.
- **SC-003**: 0 catalogue items hidden at Simple without a second way in.

## Assumptions

- "AI flow and core editing" is operationalised by the catalogue's primary and new-user flags plus two documented
  overrides; this keeps one source of truth (MG-584).
