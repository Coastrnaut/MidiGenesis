# Feature Specification: MG-438 Track management

**Feature Branch**: `438-mg-438-track-management`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-438 Track management: Rename, reorder, add/remove, color, instrument and group tracks. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Stable IDs, confirmation for destructive operations; undo exact. Preserve existing functionality and approved Round 3 decisions."

**Dependency and workspace seam**: This feature depends on MG-437. Track edits that belong to the song (name, order, add, remove, instrument, group) go through the studio document as exactly one undo step each. The workspace bridge (MG-327) will commit the same operations as durable revisions. A custom track colour is a view preference that already has one owner, the track layer model (MG-409/MG-410). Track management edits it there and never copies it into the song.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults (worktree agent rules). None of them is an owner approval, and no owner blocker was found.

- Q: Should a custom colour be part of the song (saved, undoable) or a view preference? → A: A view preference in the existing track layer model (MG-409 decided this, and MG-410 checks contrast there). Song undo never changes colours. Choosing "palette colour" reverts a custom colour.
- Q: What makes a removal confirmation valid? → A: A confirmation issued for that track and for the exact current song (its fingerprint). Any song change in between makes it stale, and the removal is refused.
- Q: Does renaming a locked track count as changing locked content? → A: Yes for the name, instrument and removal: a lock freezes the track as the musician left it. Order and group are arrangement metadata and stay editable.
- Q: How is a free channel chosen for a new track? → A: Drums and percussion use channel 10 (index 9). Otherwise the lowest melodic channel (0..15, except 9) not used by another track; if all are used, the lowest least-used channel, with a notice.
- Q: Are groups saved in the song? → A: Yes, as an optional label per track, written only when set, so songs without groups keep their exact saved bytes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Organise tracks without losing identity (Priority: P1)

The musician renames "Track 3" to "Counter melody", moves it up next to the lead, and puts both in a group called "Melody". Each change is one undo step, and undo restores the song exactly. Everything that refers to the track keeps working, because its identity never changes: colour, layer visibility, selection and the timeline lane.

**Why this priority**: Stable identity and exact undo are the acceptance gate.

**Independent Test**: For every operation, the identities of all tracks are unchanged except a newly added track, which gets a never-used identity. The song after undo equals the song before the operation.

**Acceptance Scenarios**:

1. **Given** three tracks, **When** the third is moved to position one, **Then** the order changes, the identities and contents are unchanged, and one undo restores the old order.
2. **Given** a track, **When** it is renamed to an empty or whitespace-only name, **Then** the rename is refused and nothing changes.
3. **Given** two tracks, **When** both are put in group "Melody", **Then** both show the group, and an empty group name removes them from the group.

---

### User Story 2 - Remove only after confirming (Priority: P1)

The musician removes a track. Before anything happens they see what will be lost (track name, number of notes and controller events) and must confirm. Cancelling changes nothing. A confirmed removal is one undo step, and undo brings the track back with the same identity and content. A locked track cannot be removed.

**Why this priority**: Destructive operations require confirmation (acceptance gate).

**Independent Test**: A removal without the confirmation issued for the current song is refused. A removal with it removes exactly that track. Undo restores the song exactly. A later new track never reuses the removed identity.

---

### User Story 3 - Add a track and choose its instrument (Priority: P2)

The musician adds a new track with a name, role and instrument (General MIDI program). It gets a free MIDI channel (drums and percussion always use channel 10), a new identity, and appears at the end of the list. They change an existing track's instrument; a locked track's instrument cannot change.

**Independent Test**: An added track has a unique identity greater than every identity ever issued in the song, and a channel not used by other melodic tracks when one is free.

---

### User Story 4 - Colour a track (Priority: P3)

The musician picks a custom colour for a track or returns it to the palette colour. A colour that would be hard to see in the current theme is refused with the measured contrast. The colour is a view preference stored with the track layers, and it follows the track's identity.

### Edge Cases

- Unknown track identity: refused ("unknown track").
- A name longer than 64 characters or containing control characters is refused. Leading and trailing spaces are trimmed.
- Moving to an index beyond the end moves to the end. A move to the same position is refused as "no change".
- Removing the last remaining track is allowed (an empty song is valid); the confirmation still applies.
- When every melodic channel is used, a new track shares the lowest-numbered least-used melodic channel, and the result says so.
- A group name longer than 64 characters is refused. Group names are case-sensitive labels, not containers, so removing all members leaves no residue.
- Locked tracks: rename, instrument change and removal are refused. Reordering and grouping are allowed, because they do not change the track's music or sound.
- A confirmation becomes invalid when the song changes after it was issued (stale), or when it was issued for a different track.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST support renaming, moving to a position, adding, removing, setting the instrument (program 0..127), and setting or clearing the group of tracks.
- **FR-002**: No operation MUST change any existing track's identity. Added tracks MUST receive a new identity never issued before in the song.
- **FR-003**: Each song operation MUST be exactly one undo step, and undo MUST restore the previous song exactly.
- **FR-004**: Removal MUST require a confirmation that names the track and the amount of material lost. The confirmation MUST be bound to that track and to the current song, so it is refused if either differs. Without confirmation, removal MUST be refused.
- **FR-005**: Locked tracks MUST refuse rename, instrument change and removal, with a message naming the lock.
- **FR-006**: Custom colours MUST be validated for contrast against the current theme and stored in the track layer model (the single owner of view colours). They are never stored in the song.
- **FR-007**: Groups MUST be saved with the song and survive save and load. Songs without groups MUST save byte-identically to before (existing fixture hashes unchanged).
- **FR-008**: The operations MUST NOT require a GUI, the network or an audio device.
- **FR-009**: A keyboard-operable studio panel MUST offer every operation, with an accessible name for every control, a confirmation dialog for removal, and status text describing each result. The panel is not docked in this feature.

- **FR-010**: Track management MUST involve no provider, network, transcript or personal data; only the song and the local track layer preferences are touched.

### Key Entities

- **Track**: identity, name, role, channel, program, lock, mute, solo, notes and controller events. New: group label (optional).
- **Removal confirmation**: track identity, song fingerprint, name, note and controller counts.
- **Track layer**: the view preference per track identity, including the optional custom colour (existing).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Across all operations in the test suite, 0 existing track identities change, and every added identity is unique.
- **SC-002**: For every operation, undo restores the song with 0 differences.
- **SC-003**: 100% of removal attempts without a valid confirmation are refused, with the song unchanged.
- **SC-004**: Existing fixture songs save with 0 byte differences.
- **SC-005**: 100% of panel controls have accessible names and are reachable by keyboard.

## Assumptions

- Track order is the song's track order, which is also the order of tracks in exported MIDI. The layer model's display order remains a separate view preference (MG-409), and reordering in the panel changes the song order.
- Groups are flat labels (no nesting, no group mute or solo). Group bus routing is a non-goal.
- Non-goals: audio routing, track templates, drag-and-drop reordering in this feature (keyboard and buttons first), docking the panel.
