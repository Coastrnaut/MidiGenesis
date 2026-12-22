# Feature Specification: An oversized view is refused and the song is still saved

**Feature Branch**: `feat/spec-ahead-4` | **Created**: 2026-12-22 | **Status**: Draft
**Input**: MG-1620 (CAP-0225 AC-2): an oversized layout preference is refused with a view-state message, and the song is still saved.
Test `backlog.cap_0225.ac02_oversized_preference_refused_song_saved` [fail: the song save fails because of the preference].
**Source**: ledger MG-1620 (CAP-0225). Related: MG-404 (the song's saved view: workspace, level, zoom, scroll, hidden tracks).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Should an oversized view be cut down to fit instead of refused? â†’ A: No: it is refused whole (the ledger says refused); the person keeps
  working with the view on screen
- Q: Where does the message appear? â†’ A: In the studio's status line and the view message the shell keeps (the existing view message
  text "The view of this song was not saved (...); the song itself is not affected.")
- Q: Is the size check repeated every autosave? â†’ A: Yes, but the message is shown once per oversized view text, not on every autosave tick

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A view that is too large never costs the song (Priority: P1)

A musician hides hundreds of tracks or otherwise ends with a view (the layout preference kept with the song) larger than the view limit.
When the view is saved, the view is refused and the person is told, in words about the view, that the view was not kept and the song is
not affected. Every musical change made before and after is saved as usual.

**Why this priority**: a view setting must never be the reason a song change is lost.

**Independent Test**: on a workspace song, a song change is saved, an oversized view is refused with the view message, a second song change
is saved, and both changes are in the song; the earlier view is kept unchanged.

**Acceptance Scenarios**:

1. **Given** a view whose saved text is larger than 4096 bytes, **When** it is saved, **Then** it is refused with the view-size message
   (`ws.service.view_value`) and nothing about the song changes.
2. **Given** a view with more hidden tracks than the view allows (256), **When** it is prepared for saving, **Then** it is refused with the
   view-size message (`shell.view.too_large`) instead of being dropped without a word.
3. **Given** a refused view, **When** the person then changes the song and it is saved, **Then** the song version is stored and the
   history grows by exactly one version.
4. **Given** a view saved earlier, **When** a later oversized view is refused, **Then** the earlier view is still the one restored.

### Edge Cases

- A view of exactly 4096 bytes is kept (the limit is inclusive).
- A refused view writes no version, event or decision.
- A read-only song (open in another window) never writes the view, as today, and shows no size message.
- The periodic view save repeats the check; the message is shown once for the same oversized view, not on every save tick.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A view larger than the view limit (4096 bytes of saved text, or more than 256 hidden tracks) MUST be refused with a message
  that names the view and says the song is not affected.
- **FR-002**: The refusal MUST NOT change the song: no version, event or decision, and the earlier view stays.
- **FR-003**: Saving song changes MUST keep working after a refused view, in the same session.
- **FR-004**: The studio MUST show the view-size message on both paths (the size of the saved text and the hidden-track count); today the
  hidden-track path is silent. The message is shown once for the same oversized view, not on every periodic save.
- **FR-005**: Stored songs and views are unchanged; no stored field is added.

### Key Entities

- **Song view**: the person's layout of one branch of a song (MG-404), kept beside the song and never part of its history.

## Success Criteria *(mandatory)*

- **SC-001**: 2 of 2 oversized views (by size, by hidden tracks) are refused with the view message; 0 are dropped without a message.
- **SC-002**: The song gains exactly the 2 versions saved around the refusal; the earlier view reads back unchanged.
- **SC-003**: Planted faults (refusal that fails the song save; silent drop; trimming; an exclusive limit) make the test fail.
- **SC-004**: In the studio (split, studio window slot), both refusal paths show the message once; proven by that slot's test.

## Assumptions

- Song kinds: workspace songs keep the view in the workspace; an untitled or classic song keeps its view in the studio settings
  (studio_shell's legacy key) and is covered by the studio message only.
- The studio message is a src/gui change: a split for the studio window slot. The Qt-free part (refusal, song still saved) is this
  feature's test.
- Offline; no provider calls or spend; no metric registry rows.
