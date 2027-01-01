# Feature Specification: MG-2559 Editing context after a setup retry (extends MG-538)

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Rule-8 addition to the passed MG-538 shortcut help (source R8-286, unit CX015-0113). AC-1: show the editing context after a setup retry, on the studio screen (test backlog.r8_286.ac01). AC-2 (usability of the listed keys on localized keyboard layouts) belongs to MG-5154; no work here.

## Smallest testable reading

The source unit's text is not in the repository, so the smallest testable reading is stated here and should be confirmed by the lead:

- **Setup retry** = the Retry control of the studio window's AI connection status (the one setup step the studio window lets a person retry in place). It checks the same provider again; nothing is resent and no other provider is used.
- **The gap on main**: a keyboard user moves from the editor (for example the piano roll) to Retry and presses it. Retry hides itself while the check runs, so keyboard focus is left on nothing in particular, and after the check nothing tells the person where they were editing. They have to find the roll again and work out which tracks it edits.
- **Show the editing context** = after the retry, keyboard focus goes back to the editor the person came from, and the status line says what that editor is editing (for the roll, its existing mode text, for example "Focus mode: editing track Bass only; other tracks are context.").

## Clarifications

### Session 2026-12-22

- Q: When does focus go back: when Retry hides, or when the check ends? → A: At once, when Retry hides at the start of the check (focus is never left on a hidden control). The "Back to editing" line follows when the check ends, and only if focus is still in that editor.
- Q: What happens when a provider has no check to run? → A: Focus returns at once and the line is shown at once.
- Q: Which editor counts as "the one they came from"? → A: The last of these that had keyboard focus: the piano roll, the arrangement timeline, the track panel, the MGL editor, if it is still visible and enabled. Buttons, lists and labels passed on the way with Tab, and everything in the status bar, do not change it; nor does one of these editors that is only passed with Tab while another was in use. (Corrected 2027-01-01 from the research note QTI, checked against the code.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Back to editing after Retry (Priority: P1)

A keyboard user is editing the bass in the roll. The AI connection failed, so they Tab to Retry in the status bar and press Space. When the check ends (connected or failed again), focus is back in the roll on the same note, and the status line reads "AI connected: Local model, x. Back to editing: Focus mode: editing track Bass only; other tracks are context."

**Why this priority**: The only ask of this id.

**Independent Test**: With a scripted (mock) check, a retry started from the keyboard returns focus to the roll and shows its mode text; the song, its revision and the roll's selection and cursor are unchanged.

**Acceptance Scenarios**:

1. **Given** focus came to Retry from the roll and the check succeeds, **When** it ends, **Then** focus is in the roll, the note cursor and selection are as before, and the status line gives the outcome, then "Back to editing:" followed by the roll's mode text.
2. **Given** the same start and the check fails again, **When** it ends, **Then** the failure is announced as today, Retry shows again, and focus is still returned to the roll with the failure text and the same line after it (the person can Tab back to Retry).
3. **Given** focus went back to the roll and the person then moved it elsewhere while the check ran (for example into the track panel), **When** it ends, **Then** focus stays where they put it and no "Back to editing" line is shown.
4. **Given** focus came to Retry from an editor other than the roll (for example the MGL editor or the track panel), **When** the check ends, **Then** focus returns there and the status line names that editor by its accessible name.
5. **Given** Retry was clicked with the pointer while focus was in the roll (the click moves focus to Retry), **When** the check ends, **Then** the same rule applies: focus returns to the editor that had it before Retry.
6. **Given** MG-538 as passed (no return, no line), **When** the test runs, **Then** it fails.

### Edge Cases

- The editor the person came from was closed or hidden during the check: focus goes to the studio window's main editing area by the existing rule, and the line names nothing ("Back to editing" is not shown).
- Retry pressed twice quickly: only one check runs (as today); one return and one line.
- The status line is busy with a newer message (for example a save result) when the check ends: the newer message is not replaced; the line is still announced through the studio window's accessible alerts, politely.
- Nothing about the provider changes: same provider, no resend, no switch, no new consent, as MG-590 already guarantees.
- Classic `.mgproj` songs and song-workspace songs: nothing is edited; the roll's cursor, selection and the song's revision are unchanged in both.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a retry of the AI connection was started while keyboard focus was on Retry, and the person had come to Retry from an editor of the studio window (Clarifications Q3), focus MUST return to that editor as soon as Retry hides (Clarifications Q1).
- **FR-002**: When the check ends (or at once when no check runs, Clarifications Q2) and focus is still in that editor, the studio window MUST show "Back to editing: <context>" in its status line and announce it politely, where <context> is the roll's mode text for the roll and the editor's accessible name for other editors. One status text is shown: the outcome first, then the context. After a failed check the full failure text comes first and keeps its urgent announcement. The context stays for 10 seconds unless a newer status message replaces it; the outcome then stays as today. If a message from another source arrived since the check began, the status bar keeps it and the line is only announced to a screen reader.
- **FR-003**: Focus MUST never be left on the hidden Retry control; when there is no editor to return to (Edge Cases), the existing focus rule of the window applies.
- **FR-004**: The return MUST not change the song, its revision, the active track, the roll's note cursor or the selection.
- **FR-005**: No provider behaviour changes: the same provider is checked, nothing is resent, there is no switch to another provider and no new consent; in tests the check is scripted (mock) and contacts nothing, and mocks never count as real models.
- **FR-006**: The test MUST fail on MG-538 as passed and on a planted return that leaves focus on the hidden Retry.

## Success Criteria *(mandatory)*

- **SC-001**: In 2 of 2 outcomes (connected, failed again), focus is back in the editor the person came from.
- **SC-002**: 1 "Back to editing" line per retry that returns focus, 0 when the person moved away.
- **SC-003**: 0 changes to the song, revision, cursor or selection.
- **SC-004**: Each planted fault fails the test. (Not run: decision 494, no risk area; the test checks the focus, the line and its absence directly.)

## Assumptions

- "Editor" means the roll, the track panel, the MGL editor and the other studio window panels that take keyboard focus; the status bar and its controls are not editors.
- The keyboard reference (F1, MG-538) is unchanged by this id.
- No metric registry rows; nothing the CHART reads. GUI parts belong to the studio window slot. About 2 h; no split.
