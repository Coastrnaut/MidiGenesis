# Feature Specification: MG-2430 Extends MG-308 Accessibility research (AI edits announced to screen readers)

**Feature Branch**: `2430-mg-2430-extends-mg-308-accessibility-research` (spec folder only; work on group branch feat/r7-g110-studio-window)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2430 Extends MG-308 Accessibility research. Rule-8 addition to the passed MG-308 (source R8-157; codex-wave-009:142-143). AC-1: announce an AI edit to the screen reader through the accessibility tree (test backlog.r8_157.ac01, plus a planted variant: MG-308's passed behaviour, where an applied AI change only updates the 'changes wait for your approval' count, must be caught)."

## Clarifications

### Session 2026-12-22

Answered autonomously with the recommended reversible defaults (no owner approval implied).

- Q: Where is the announcement raised? → A: through the existing alert centre of the studio window (MG-537), as a new
  "AI change" alert kind on the status bar, polite level; the status bar shows the same text.
- Q: Which approval routes count as an AI change? → A: approvals that record an AI author: composer session proposals
  (authored by a provider model, or by the offline engines, which count as an AI role). Other apply routes that record
  no AI author are out of scope and listed as an open point.
- Q: Is the existing "N changes wait for your approval" announcement kept? → A: yes, unchanged; it follows the AI-change
  announcement, so an approval may raise both. Counts in the success criteria are of "AI change" announcements only.
- Q: How is "what it changed" worded? → A: the changed tracks by name (at most three, then "and N more") and the bar
  range of the changed notes ("bars 5-8", bars counted from 1 by the song's meter); when no note changed, "song settings".
- Q: Is a repeated identical message dropped, as other alerts are? → A: no message repeats in practice, because each
  applied change names its new version; a "not applied" message with the same reason as the previous one is still
  announced, because each refusal is a new decision.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A screen reader user hears that an AI change landed in the song (Priority: P1)

A person who uses a screen reader works with the AI composer. They approve a staged change that an AI role made. The
change is written into the song as a new version. Today (MG-308 and MG-537) the screen reader only hears that the
number of changes waiting for approval went down; it never hears that the song itself was changed by the AI, by
which role, where, and how to take it back. With this feature the studio speaks one short polite message: an AI change
was applied, the role and what it changed, who made it (the provider and model, or the offline engines), the new
version, and that Undo reverts it. Keyboard focus stays where it was and no window opens.

**Why this priority**: an AI change that a screen reader user cannot hear about is a silent change to their song; it
is the whole ask of this feature.

**Independent Test**: open a song workspace in the Studio 2.0 window, run an offline composer session, approve one
staged AI change, and record the announcements raised on the accessibility tree.

**Acceptance Scenarios**:

1. **Given** a composer session with a staged AI change and a screen reader client listening, **When** the person
   approves it and it is stored as a new version, **Then** exactly one polite announcement is raised that starts with
   "AI change applied", names the role, the tracks and bars it changed, the author (provider and model, or "offline
   engines"), the new version number, and says "Undo reverts it"; the focused control is the same before and after.
2. **Given** the same session, **When** the approval is refused (for example the song changed since the session was
   prepared), **Then** one announcement says the AI change was not applied and why, and no "applied" announcement is
   raised.
3. **Given** the person edits notes by hand, **When** the edit is stored, **Then** no "AI change applied" announcement
   is raised.
4. **Given** the MG-308 passed behaviour (an approval only updates the count of changes waiting), **When** the same
   approval runs, **Then** the check reports that no AI-change announcement was raised (the planted variant fails).

### Edge Cases

- Several AI changes approved one after another: each is announced once, in order (each names its own version).
- Two refusals with the same reason: each is announced.
- An AI change with no notes changed (for example a tempo or section change): the message says "song settings"
  instead of tracks and bars.
- A change touching many tracks: at most three track names are listed, then "and N more".
- No accessibility client active: the same text is still shown as status text; nothing else changes.
- The announcement text never contains prompt text, provider responses, keys or file paths; only role, tracks, bars,
  author labels and the version.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When an AI-authored change is approved and stored as a new version, the studio MUST raise exactly one
  polite announcement on the accessibility tree and show the same text as status text.
- **FR-002**: The announcement MUST start with "AI change applied" and MUST name the role, what it changed (tracks and
  bar range, or "song settings" when no note changed), the author (provider and model, or "offline engines"), the new version
  number, and "Undo reverts it". When the version is not known, the version part is left out. A scripted mock provider
  is named with "(mock)" after its label, never as a real model.
- **FR-003**: The announcement MUST NOT move keyboard focus or open a window.
- **FR-004**: A refused approval of an AI change MUST be announced once as "AI change not applied" with the reason
  code and short reason, and MUST NOT raise an "applied" announcement.
- **FR-005**: Edits made by the person, including composer proposals whose recorded author is the person, MUST NOT raise an AI-change announcement.
- **FR-006**: The announcement text MUST be built by a Qt-free text rule so the wording is checked without the window,
  and MUST contain no prompt or response text, keys, tokens or paths.
- **FR-007**: Track lists longer than three MUST be shortened to three names plus "and N more"; the bar range is that
  of the changed notes, counted from 1 by the song's meter ("bars 5-8", or "bar 5" for one bar), and a change with no
  note changes reads "song settings".
- **FR-010**: The existing "changes wait for your approval" announcement (MG-537) MUST stay unchanged.
- **FR-008**: The check behind test backlog.r8_157.ac01 MUST have a planted variant that restores the MG-308 passed
  behaviour (count-only announcement) and MUST report it as a failure.
- **FR-009**: No provider is called: the tests use the offline engines and fakes only.

### Key Entities

- **AI change announcement**: role, changed tracks, bar range or changed property, author (provider and model, or
  offline engines), version number, outcome (applied or not applied with reason).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 1 approved AI change, exactly 1 "AI change applied" announcement is raised and it contains all 5
  parts (role, what changed, author, version, "Undo reverts it").
- **SC-002**: Focus is unchanged and 0 windows open during the announcement.
- **SC-003**: For 1 refused approval, 1 "not applied" announcement and 0 "applied" announcements are raised.
- **SC-004**: For 1 manual edit, 0 AI-change announcements are raised.
- **SC-005**: The planted variant (MG-308 passed behaviour) is caught: 1 of 1.

## Assumptions

- The person's screen reader reads polite announcements from the accessibility tree (UI Automation notifications on
  Windows); MG-537's alert center already raises them, and this feature adds a new alert source.
- "AI change" means a composer session proposal authored by an AI role (a provider model or the offline engines) and
  approved by the person; other AI paths that apply through the same approval route are covered by the same rule.
- Real screen reader walkthroughs (Narrator, NVDA) stay with the owner (MG-540); this feature gives automated offscreen
  evidence only.
- Research-owned docs/lab text is not changed.
