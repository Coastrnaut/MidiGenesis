# Feature Specification: Record arm and other track actions use the active track of the roll in front

**Feature Branch**: `feat/mg-4479-4635-lock-ref-write-order`

**Created**: 2026-12-26

**Status**: Draft

**Input**: User description: "MG-4986. Record arm, Regenerate selection, Mark hook, the extension command, Private parts and Merge use the single-track roll's track, also when the person works in the layered roll. Track 2 active in the layered roll, Record arm: the take goes to track 1. New rule: commands on the active track use the active track of the roll in front. Source: research JPEND RRR.md, lines 51-53."

## Background

The main window's editor has two tabs, "Layered roll" and "Single-track roll" (studio_shell.cpp:608-611 at 4fd72c77b9).
Six commands that work on "the active track" ask only the single-track roll which track that is (mainwindow.cpp at
4fd72c77b9): Record arm (:1259), Regenerate selection (:3031, :3034), Mark hook (:2758), the extension command (:3007),
Private parts (:1164) and Merge (:1107). After Alt+Up/Down in the layered roll, or a click on a timeline lane, the two rolls
name different tracks, so these commands act on a track the person is not looking at. Example: track 2 is active in the
layered roll, Record arm: the take goes to track 1. The status bar names the armed track, and Regenerate and the extension
command only propose, so the fault is visible, but the person has to notice it.

## Clarifications

### Session 2026-12-26

- Q: Is "the roll in front" decided by the shown tab or by where the keyboard focus is? → A: By the shown editor tab. A command started from the menu, a dock or a shortcut while focus is elsewhere still uses the shown tab's roll.
- Q: Does an armed track move when the person later switches tab or track? → A: No. Record arm fixes the track at the moment of arming, as today; a later message of the recorder names the same track.
- Q: Which text is "the status text" of Record arm? → A: The recorder's message in the main window's status bar, "Armed for recording: Bass" for a track named Bass. Not the transport status line, which keeps naming the single-track roll's track (Edge Cases). (2026-12-28)
- Q: What counts when the editor shows a tab that is neither roll? → A: The roll tab shown last; before any roll tab has been shown, the layered roll when the shell is present (it is the first tab), else the single-track roll.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - In the layered roll, track commands take its active track (Priority: P1)

A person works in the layered roll tab with track 2 active and uses one of the six commands.

**Why this priority**: a recording into the wrong track, or a hook or private mark on the wrong track, is the fault.

**Independent Test**: the main window with the layered roll tab in front, track 1 active in the single-track roll and
track 2 active in the layered roll (made active through the layered roll only); each command is started and the track it
uses is read from its result.

**Acceptance Scenarios**:

1. **Given** that state, **When** the person uses Record arm, **Then** track 2 is armed and the status bar shows "Armed for recording: " with the name of track 2.
   [planted: the single-track roll's track]
2. **Given** that state and a selection of bars, **When** the person uses Regenerate selection, **Then** the proposal is for
   track 2. [planted]
3. **Given** that state and a selection of bars, **When** the person uses Mark hook, **Then** the hook is marked on track 2.
   [planted]
4. **Given** that state and an enabled extension, **When** the person runs it, **Then** it works on track 2. [planted]
5. **Given** that state, **When** the person opens Private parts, **Then** the dialog opens on track 2. [planted]
6. **Given** that state, **When** the person opens Merge, **Then** the dialog's track is track 2. [planted]

---

### User Story 2 - In the single-track roll, they take its track (Priority: P1)

**Why this priority**: the naive fix (always the layered roll) breaks the other tab.

**Independent Test**: the same state with the single-track roll tab in front; each command uses track 1.

**Acceptance Scenarios**:

1. **Given** the single-track roll tab in front with track 1, and track 2 active in the layered roll, **When** each of the six
   commands is used, **Then** it takes track 1.
2. **Given** the layered roll tab in front with no active track, and track 2 in the single-track roll, **When** each of the six commands is
   used, **Then** none takes track 2, and each does what the Edge Cases say for no track (FR-004).
3. **Given** track 1 in the single-track roll and track 2 active in the layered roll, **When** a tab that is neither roll is shown and one of the
   commands is used, **Then** it takes the track of the roll tab that was shown last (FR-001). Today the editor has only the two roll tabs.

### Edge Cases

- No track active in the roll in front: each command behaves as today with no track. Record arm says "There is no track to arm."; Regenerate
  selection and the extension command say "select a track first"; Mark hook says "The hook mark is unchanged: select a track first"; Private
  parts opens at the top of its list with nothing ticked; Merge opens without a track for "Active track only".
- An armed track stays armed when the person later switches tab or track (as today).
- A locked active track in the layered roll: the commands refuse as today (for example "The track is locked: unlock it to record into it.").
- A main window without the studio shell's editor tabs: the single-track roll is the roll in front, as today.
- The transport status line and the session view's remembered track keep reading the single-track roll. Out of scope, because neither starts a
  command on a track: they only tell and keep which track that roll shows. That roll's own key strip keeps its track too (MG-4489).
- MG-4489 and MG-4519 are built first on the same branch; all three change src/gui/studio_shell.cpp, and MG-4519 also changes studio_shell.h.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: "The roll in front" MUST be the roll of the editor tab currently shown (not the keyboard focus): the layered
  roll for "Layered roll", the single-track roll for "Single-track roll"; for another tab, the roll tab shown last (the
  layered roll before any was shown); without those tabs, the single-track roll.
- **FR-002**: Record arm, Regenerate selection, Mark hook, the extension command, Private parts and Merge MUST use the active
  track of the roll in front at the moment they start.
- **FR-003**: With the single-track roll in front, every one of the six MUST give the same result as today.
- **FR-004**: With no active track in the roll in front (including the roll tab shown last, for another tab), each MUST
  behave as today with no track; it MUST NOT fall back to the other roll's track.
- **FR-005**: Each command's result MUST name or use only that track; the existing texts are kept (no new text).
- **FR-006**: The test MUST start each command through the main window (its action or its own function) with the track made
  active only through the layered roll, and one plant per command (that command asks the single-track roll) MUST turn its
  case red with its own failure and green again after revert.

### Key Entities

- **Roll in front**: the roll of the editor tab currently shown.
- **Active track of a roll**: the track that roll edits; each roll has its own.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the layered roll tab, all six commands use the layered roll's active track (6 of 6 cases).
- **SC-002**: In the single-track roll tab, all six use the single-track roll's track (6 of 6), as today.
- **SC-003**: Six plants, one per command, each red on its own case and green after revert.

## Assumptions

- The commands' own rules (locks, proposals instead of edits, dialogs) are unchanged.
- No new text is shown.
