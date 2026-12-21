# Feature Specification: Finding audition panel docked in the studio (MG-3794)

**Feature Branch**: `feat/g-critique-3`

**Created**: 2026-12-20

**Status**: Draft

**Input**: Ledger MG-3794 (follow-up of MG-3779, lead allocation of 2026-12-20): "Make the finding audition panel reachable in the studio window; refresh its published song and findings on each revision. AC-1: The finding audition panel opens from the studio window by menu and keyboard, and shows the current song's findings. Test gui.critique.finding_audition_docked. AC-2: After a new revision the panel refreshes its song and findings, and never auditions a finding from an older revision. Test gui.critique.finding_audition_refreshes_on_revision."

## Clarifications

### Session 2026-12-20

Autonomous run: documented defaults, reversible, not owner approvals.

- Q: Is the panel a tab of the Compare dock or a panel of its own? → A: A panel of its own. The Compare A/B accepts candidates; a repair is only heard, so sharing its pair and its Accept command would be unsafe.
- Q: Which key opens it? → A: Ctrl+Alt+F, free in the keyboard reference, beside the other Ctrl+Alt commands.
- Q: When does the loaded pair become out of date? → A: At once when the song shown differs from the song the pair was made from; a change notice that leaves the song equal keeps everything.
- Q: Where do the details of a MIDI import live? → A: With the open song for this session only; they follow undo and redo between songs and are not saved.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Open the panel from the studio window (Priority: P1)

A musician has imported a MIDI file in which one note was never ended. They open the finding audition panel from the View
menu, or with its key, and see the findings of the song that is open, each with its place and message. They choose the
hanging note and hear the place before and after the repair.

**Why this priority**: Today the panel exists but no command of the studio opens it.

**Independent Test**: Import a file with a hanging note in the studio window, open the panel with the menu command and
again with the key: it is visible, has the keyboard focus, lists the finding, and auditions it.

**Acceptance Scenarios**:

1. **Given** the studio window with an imported song that has a hanging note, **When** the musician chooses View > Panels > Finding audition, **Then** the panel is shown and focused and lists that finding with its place.
2. **Given** the same window with the panel hidden, **When** the musician presses the panel's key, **Then** the panel is shown and focused in the same way.
3. **Given** the panel with a chosen finding, **When** the musician auditions it, **Then** the song before and after the repair is loaded at the finding's bar as in MG-3779, and nothing of the song changes.

### User Story 2 - The panel follows the song (Priority: P1)

The musician edits, undoes or opens another song while the panel is open. The panel shows the findings of the song as it
is now. A before and after pair prepared from the older song can no longer be played, and the panel says so.

**Why this priority**: Hearing a repair of a song that no longer exists misleads the musician.

**Independent Test**: Audition a finding, then edit the song: the pair is refused for playback with a reason; the list is
that of the new song; a finding that no longer exists is not in the list and cannot be auditioned.

**Acceptance Scenarios**:

1. **Given** a loaded audition, **When** a new revision of the song appears (edit, undo, redo, another writer, another song), **Then** the loaded pair is stopped and marked out of date at once, playing it is refused, and the panel asks to audition again.
2. **Given** a new revision, **When** the musician auditions a finding right away, **Then** the pair is built from the new revision only.
3. **Given** a chosen finding that the new revision no longer has, **When** the panel refreshes, **Then** nothing is chosen and the audition button is off.
4. **Given** a chosen finding that the new revision still has, **When** the panel refreshes, **Then** it stays chosen.

### Edge Cases

- The panel is hidden when the song changes: the findings are worked out when it is shown again, before anything can be auditioned.
- The song did not come from a MIDI import: hanging notes cannot be judged; the list says so and that entry is refused when auditioned.
- A project saved and opened again: the import details are not stored with the project, so the same entry is shown as "not estimable".
- The Compare dock holds an A/B pair when a finding is auditioned (or the other way round): the earlier pair is unloaded first, so neither place can play the other's material and a candidate can never be accepted while a repair is heard.
- No song or an empty song: the list says there is nothing to audition or that nothing can be judged; the button is off without a choice.
- A change notice without a change of the song (for example a save): the list, the choice and the loaded pair stay.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio window MUST offer the finding audition panel as a panel of its own, opened by View > Panels > Finding audition and by the key Ctrl+Alt+F; both show, raise and focus it.
- **FR-002**: The panel MUST list the findings of the song that is open now, including those that need the details of its MIDI import while the imported song is open.
- **FR-003**: On each new revision the panel MUST replace its song and findings; the findings may be worked out later while the panel is hidden, but always before an audition.
- **FR-004**: On a new revision a loaded finding audition MUST be stopped and marked out of date before control returns to the musician; play and switch are refused until a finding is auditioned again, and the panel says so in words.
- **FR-005**: An audition MUST always be built from the current revision; a finding that the current revision does not have MUST NOT be auditioned.
- **FR-006**: A chosen finding that still exists in the new revision (same code, same notes, same place) stays chosen; otherwise nothing is chosen.
- **FR-007**: The finding audition and the Compare dock's A/B MUST never hold a pair at the same time; loading one unloads the other.
- **FR-008**: The panel MUST NOT offer to accept side B: a repair is only heard here; nothing is written to the song and nothing is sent.
- **FR-009**: The new command, its key and the panel's own keys MUST be listed in the keyboard reference, the shortcut help and the command palette, and the panel MUST have its help text and empty state like every other panel.

### Key Entities

- **Current song**: the version the studio shows, with its import details when it was imported in this session.
- **Panel state**: the listed findings, the choice, and whether the loaded pair belongs to the current song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The panel opens with 1 key press or 3 menu choices, and has the focus (`gui.critique.finding_audition_docked`).
- **SC-002**: After each of an edit, an undo and a new song, 0 auditions of the older revision can be played (`gui.critique.finding_audition_refreshes_on_revision`).
- **SC-003**: The song is byte-identical before and after opening the panel and auditioning (`gui.critique.finding_audition_docked`).
- **SC-004**: With the Compare A/B and the finding audition used in turn, at most 1 of them holds a pair at any time (`gui.critique.finding_audition_docked`).

## Assumptions

- Depends on MG-3779 (the panel and its audition rule), MG-1055 and MG-1057 (findings and repairs) and MG-500 (A/B).
- The panel belongs to the Edit page at the professional level; other pages reach it by the same command. The classic window layout is unchanged.
- Undo back to the imported version keeps its import details within the session.
- Storing the import details in the project is not part of this feature. No listening is claimed; tests check loaded material and refusals.
