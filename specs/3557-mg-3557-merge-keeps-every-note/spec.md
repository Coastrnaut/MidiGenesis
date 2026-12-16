# Feature Specification: Merging versions never loses notes of a removed or renamed track

**Feature Branch**: `feat/b1000-album-app` (ledger id MG-3557, follow-up of MG-384, MG-385 and MG-3552)

**Created**: 2026-12-13

**Status**: Draft

**Input**: User description: "merging versions never loses notes of a removed or renamed track. (1) One side renames, the other
removes: keep current gives the track with all its notes, take incoming follows the other side completely; both directions. (2) One
side removes, the other changes: take incoming brings the track back with all notes of that version, changed or not; keep current
leaves it removed. (3) Controllers, bends, programs and marks of that track come and go with it. (4) Merges without such conflicts
stay byte-identical. Hand trial: two versions of a small song, merged both ways, notes counted."

## Background

A person works on two versions of a song and merges them. In one version a track was removed, in the other one it was renamed or
changed. The program then asks: keep current, or take incoming? Today the answer is followed only for the name and sound of the track.
Its notes were already handled one by one before the question is asked, so:

- **Keep current** on a renamed track leaves the track there, but without the notes that nobody changed.
- **Take incoming** on a track that is gone here brings it back with only the notes that the other version changed or added.
- When only notes were changed in the other version, the track cannot come back at all: the merge stops with an error.

In all three cases notes of the person are lost or cannot be reached.

## Clarifications

### Session 2026-12-13

Autonomous defaults (reversible decisions, nobody was asked).

- Q: One version removed the track, the other one only took notes away from it. Is that a change? → A: Yes. The person worked on the
  track, so the question is asked. (Before this feature the track was removed without a question.)
- Q: Only some bars are merged. What happens to a question about a whole track? → A: The answer counts for the whole track: it comes or
  goes complete. If the current version removed the track, the question comes only when the other version changed the track itself or a
  note in these bars. If the other version removed it, any change of the current version counts, because the removal would take it all.
- Q: A track comes back, and the current version had already moved one of its notes to another track. → A: The moved note stays where the
  person put it, and the track that comes back has all its notes. So this note is there twice; one of the two has a new number.
- Q: The person types another name for a track that is missing in one version. → A: The track has the typed name and the notes, marks
  and engine record of the version that has it.
- Q: A locked note is in a track that the other version removed and the current one changed. → A: The whole question is "locked": only
  keep current is offered, as for every locked thing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep my track (Priority: P1)

In my version I renamed or changed a track. The other version removed it. I keep mine, and it is still complete.

**Why this priority**: a person who says "keep mine" must not lose anything.

**Independent Test**: merge a version without the track into a version that renamed it, keep current, and compare the notes.

**Acceptance Scenarios**:

1. **Given** I renamed the track and the other version removed it, **When** I keep current, **Then** the track has my name and all its
   notes.
2. **Given** I changed one note of the track and the other version removed the track, **When** I keep current, **Then** the track has
   all its notes, the changed one and the others.
3. **Given** one of these cases, **When** I take incoming, **Then** the track is gone with its notes, bends, sound and marks.

### User Story 2 - Bring the other track back (Priority: P1)

I removed a track. The other version renamed or changed it. I take the other version, and the whole track is back.

**Independent Test**: merge a version that changed the track into a version without it, take incoming, and compare the notes.

**Acceptance Scenarios**:

1. **Given** I removed the track and the other version renamed it, **When** I take incoming, **Then** the track is back with the new
   name and all notes of that version.
2. **Given** I removed the track and the other version changed one of its eight notes and added one, **When** I take incoming, **Then**
   the track is back with nine notes.
3. **Given** one of these cases, **When** I keep current, **Then** the track stays away and none of its notes is in another track.

### User Story 3 - One question for one track (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a track that one version removed and the other one changed in many notes, **When** the merge is prepared, **Then** there is
   one question for the whole track and none for its single notes, and it says how many notes each version has.

### Edge Cases

- Both versions added something after they split, and the numbers of two notes are the same: the note that comes back gets a new number.
  No note replaces another one.
- A note was moved from the removed track to another track in the version that removed it.
- The track, one of its notes or its bars are locked in the current version.
- Only some bars are merged.
- The person takes the state before the split, or types another name.
- The current version had moved a note of the track to another track before it removed the track.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When one version removed a track and the other one changed it, the person MUST be asked one question about the whole
  track, and MUST NOT be asked about its single notes. A change is another name, sound, bend, controller or setting of the track, or a
  note of it that was changed, added or taken away.
- **FR-002**: "Keep current" MUST leave the track exactly as it is in the current version: with all its notes when it is there, and
  away when it is not.
- **FR-003**: When it is offered, "take incoming" MUST follow the other version completely: the track with all notes of that version, changed or not, or no
  track at all.
- **FR-004**: "Take base" MUST give the track as it was before the versions split, with all its notes. A typed
  value MUST have the notes of the version that has the track.
- **FR-005**: A note that the removing version moved to another track MUST be in that other track when the removal is taken, and in the
  old track when the old track is kept. It MUST NOT be lost in either case, unless the
  person's answers take that other track away as well. A note that the changing version moved to another track stays in that
  other track with every answer, and there is no question about it.
- **FR-006**: Bends, controllers, the sound, the mark "only for listening here" and the record of the engines MUST come with the track
  when it comes, and MUST go with it when it goes.
- **FR-007**: No note of another track may be replaced or removed when a track comes back. A note whose number is in use gets a new
  number, and the result names both numbers.
- **FR-008**: Locked music of the current version MUST stay. When an answer would change it, only "keep current" is offered.
- **FR-009**: A merge without such a question MUST give the same bytes as before this feature. The only merge that had no question before
  and has one now is a removed track whose other version only took notes away.
- **FR-010**: The question MUST name the number of notes of the track in each version, so the person sees what is kept or lost.

### Key Entities

- **Question about a whole track**: a conflict about a track that was there before the split and is missing in exactly one of the two
  versions. Its answer covers the track and all its notes.

## Success Criteria *(mandatory)*

- **SC-001**: In a song where one version renames a track of 8 notes and the other one removes it, keeping and taking give 8 or 0
  notes, in both directions, and never a number between.
- **SC-002**: In 300 made-up pairs of versions, with a removed track in one of them, the finished merge has for each answer exactly the
  notes of the version that was chosen for that track.
- **SC-003**: Two versions of a small song made by command and merged without a removed track give the same song fingerprint with the
  program before and after this feature.

## Assumptions

- The wording of the three answers, the merge window and the commands stay as they are. A merge by command still reports the question and
  writes nothing until it is answered in the app.
- Two versions that both add a new track are not part of this feature.
- Evidence: `core.workspace_selective_merge_standalone` (extended). Written, not run; the run is
  deferred to the final test run. The hand trial is recorded in quickstart.md.
