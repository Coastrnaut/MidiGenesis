# Feature Specification: An accepted, unverified AI edit keeps showing its difference (MG-3781)

**Feature Branch**: `feat/g-studio-window-4`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-3781, split from MG-1696 (AC-3 only; AC-5 is MG-3795). Test
`backlog.cap_0247.ac03_unverified_edit_difference` [fail: no difference is shown].

## Clarifications

### Session 2026-12-20

- Q: When is an edit unverified? → A: when its reply check lists at least one clause not met or not checked at the
  moment the person applies it.
- Q: What does the first line read? → A: "Applied, not verified: section s2 "Chorus", bars 5-8." for a section edit and
  "Applied, not verified: change to the whole song." for a whole-song change, followed by one line per changed lane in
  the preview's wording ("<lane>: A added, R removed, C changed").
- Q: How long does the difference stay? → A: until another AI edit or a new AI song is applied, or the panel closes; a
  later change of the song adds the line "The song has changed since this edit.".
- Q: What if the newly applied edit is fully verified? → A: the earlier difference is removed and none is shown.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After accepting an unverified edit I still see what it changed (Priority: P1)

A musician asks the AI to edit bars of a section, reads the result and accepts it. The studio could not check whether
the edit does what the sentence asked. After the edit is in the song, the AI verbs panel still shows what changed in
that section and what was not verified, so the person can listen to exactly those places.

**Why this priority**: today the preview disappears on Apply, so an unverified change is in the song with no trace of
what it did.

**Independent Test**: accept an edit of one section whose request the studio cannot check; read the panel; compare the
numbers shown with the difference between the song before and after.

**Acceptance Scenarios**:

1. **Given** a checked reply to a section edit with a clause the studio cannot check, **When** the person applies it,
   **Then** the panel shows "Applied, not verified", the section's name and bars, the notes added, removed and changed
   per lane, and the clause that was not checked.
2. **Given** the shown difference, **When** the song changes again (an undo or another edit), **Then** the panel says
   the song has changed since that edit.
3. **Given** the shown difference, **When** the person prepares another request, **Then** the difference stays until
   another AI edit or AI song is applied.

### Edge Cases

- An edit whose every clause is verified: no difference is kept.
- A whole-song change: each changed section is listed with its lanes and bars.
- A new song made by the AI is not an edit: no difference is shown.
- An edit that is cancelled, refused or stale: nothing was applied, so an earlier difference stays and no new one appears.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After the person applies an AI edit that has at least one clause not met or not checked, the AI verbs
  panel MUST show the edit's difference for its section.
- **FR-002**: The difference MUST name the section and its bars, and give the counts of notes added, removed and changed
  for each changed lane, equal to the counts shown in the preview the person accepted.
- **FR-003**: The difference MUST state each clause that was not met and each clause the studio did not check.
- **FR-004**: The difference MUST stay visible until another AI edit or AI song is applied, and MUST say so when the song has
  changed since the edit.
- **FR-005**: Showing the difference MUST NOT write to the song, send anything or change the edit's recorded outcome.
- **FR-006**: The difference MUST be readable as text by a screen reader and by keyboard selection.

### Key Entities

- **Applied difference**: the section (or sections) and bars, counts per lane, clauses not met, clauses not checked, the
  version the edit made.

## Success Criteria *(mandatory)*

- **SC-001**: For an applied unverified section edit, 100% of its changed lanes are listed with counts equal to a
  comparison of the song before and after the edit.
- **SC-002**: The difference is shown without any further action by the person after Apply.
- **SC-003**: After one undo the difference carries the "changed since" wording.

## Assumptions

- "Unverified" means the reply check left a clause not met or not checked. Edits of the AI verbs panel are meant; edits
  applied from the Kept candidates list are out of scope.
- The difference is a view of this window. It is not saved with the song; the version history keeps the versions.
