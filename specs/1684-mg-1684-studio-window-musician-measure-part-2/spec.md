# Feature Specification: Composer view next action matches the song (MG-1684)

**Feature Branch**: `feat/g-studio-window-2`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-1684 AC-2 (CAP-0243 part 2; AC-4 merged into it): the composer view shows the typed brief and a next-action
button that matches the song state, without overflow at the minimum window size. Test
`backlog.cap_0243.ac02_composer_next_action_matches_state`.

## Already met (evidence)

The composer view is the Simple Compose page (MG-394, MG-539). Its next action comes from the first-song journey
(Empty: describe; Ready: Create song; Creating: Cancel; Created: Listen, then Open in Edit; Listened: Open in Edit;
Failed or Cancelled: Try again), shown by one primary button (MG-394 tests `gui.simple_mode.*`). The typed brief stays in
its field after a song is created. What is not met: the journey only moves forward. When the song is emptied afterwards
(a new empty song, undo back to no notes), the page still offers Listen or Open in Edit for a song with nothing in it.
No test checks the page at the minimum window size for overflow.

## Clarifications

### Session 2026-12-20

- Q: Does emptying the song also change the Failed and Cancelled states? → A: No. "Try again" starts a new creation from the brief and is allowed for an empty song; only Created and Listened, whose actions need notes, go back to the brief state.
- Q: What counts as "clipped text" at the minimum size? → A: The studio's existing clipping scan (a label, button or field whose text needs more room than it has, or a widget cut by the window edge) finds nothing on the page.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The next action is one the song allows (Priority: P1)

A musician types a brief, creates a song, listens, and later empties the song or starts a new one. The page must offer
only what the song allows: never Listen or Open in Edit for a song without notes.

**Independent Test**: drive the page through each journey state in a window at the minimum size and compare the offered
action with the song state.

**Acceptance Scenarios**:

1. **Given** an empty brief, **When** the page is shown, **Then** Create song is disabled and no next button is offered.
2. **Given** a typed brief, **When** the page is shown, **Then** Create song is the primary action.
3. **Given** a created song with notes, **When** the page is shown, **Then** Listen is the primary action, Open in Edit
   the alternative.
4. **Given** a created or listened song, **When** the song is emptied (no notes left), **Then** the page goes back to the
   brief state: Create song when the brief is still typed, the empty state otherwise; Listen and Open in Edit are not
   offered.
5. **Given** any of these states, **When** the window is at its minimum size (1280 x 720), **Then** no text of the page
   is clipped and the typed brief is still shown in full in its field (scrollable when long).

### Edge Cases

- A song emptied while it is being created: ignored (the job's result decides, as now).
- A song that gets notes again after being emptied (undo of the clearing) while no job runs: stays in the brief state;
  the person creates again or opens Edit from the menu. The page never invents a "created" state it did not see.
- A long brief (several paragraphs): the field scrolls; nothing overflows the window.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the song has no notes, the composer view MUST NOT offer Listen, Open in Edit or Export MIDI; it
  returns to Create song (brief typed) or the empty state (no brief).
- **FR-002**: The primary button MUST always be the journey's next action for the current song state (table in "Already
  met").
- **FR-003**: The typed brief MUST stay in its field through every state change of this feature.
- **FR-004**: At the minimum window size, the page MUST show no clipped text, in every journey state.
- **FR-005**: The status line MUST say the new state in words when the page returns to the brief state.

## Success Criteria *(mandatory)*

- **SC-001**: In 100% of the checked states (empty, ready, created, listened, emptied after creation), the offered action
  is one the song allows.
- **SC-002**: 0 clipped texts at 1280 x 720 in each checked state.
- **SC-003**: `backlog.cap_0243.ac02_composer_next_action_matches_state` passes offline (no provider, no network).

## Assumptions

- "Composer view" means the Simple Compose page; the Studio 2.0 AI flow has its own step button (MG-592) and is out of
  scope.
- The minimum window size is the studio's own minimum (1280 x 720).
- The song's note count is the document's composition, read when it changes.
