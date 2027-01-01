# Feature Specification: A locked note stays in its track

**Feature Branch**: `feat/mg-4818-song-data-kept` (ledger id MG-4820, spec folder `specs/4820-mg-4820-locked-note-stays-put`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4820; ruling 296; research findings Q-4 and Q-5 and R284: `studio do change.commit` with a whole song moved a locked note to
another track with exit 0 and no message; `mgl compile --base` and the MCP compile drop the words fitted to a melody without saying so.

## Background

The lock check looked for a locked note by its number in the whole song. With all its values unchanged it counted as kept, also in a track
with another instrument, where it sounds different. And a plan has no place for fitted words: the plan editor, the workbench and
`studio plan apply` name the words that a compile drops (MG-4123); the two other ways to compile over a song did not.

## Clarifications

### Session 2026-12-25 (decided by ruling or documented default)

- Q: May a locked note move to another track? → A: no; it is a lock violation and is refused like the others (ruling 296).
- Q: Which track is "its" track in the new song? → A: the one that the lock check already uses for a locked track: the same number, or the
  same name when there is no usable number, or the same place among tracks of one name. Renaming or reordering tracks moves no note.
- Q: Should a compile keep the words of a locked part? → A: no. It names them, as the other ways do; keeping them would change what a
  compile does in all places and isn't asked for here.
- Q: Which words are named? → A: those of every part that has some, locked or not, in the wording of MG-4123.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A locked note keeps its instrument (Priority: P1)

A person locks one note of the lead. A change puts that note into the bass.

**Why this priority**: the locked note sounds different, and nothing says so.

**Independent Test**: a synthetic song with one locked note; each way to change a whole song.

**Acceptance Scenarios**:

1. **Given** a locked note, **When** a change with the whole song, an edit or an assistant's change puts it into another track, **Then** the
   change is refused, nothing is stored, and the message names the note, its track, its bar and the other track.
2. **Given** a draft in which the note was moved before it was locked on main, **When** the draft is merged, **Then** the note stays in its
   track on main, or the merge is refused for the lock.
3. **Given** a locked note, **When** its track is renamed or the tracks get another order, **Then** the change is allowed.

4. **Given** a locked note that was in another track in an older version, **When** the person goes back to that version, **Then** it is
   refused as for other locked material, and the message names both tracks.

### User Story 2 - Dropped words are named (Priority: P2)

A person compiles a plan over a song that has words fitted to its melody.

**Why this priority**: the words are the person's own text; they are still in the song before, so nothing is lost for good.

**Independent Test**: a synthetic song with words on two parts, one of them locked; both ways to compile.

**Acceptance Scenarios**:

1. **Given** words on a locked and an unlocked part, **When** `mgl compile --base` or the MCP compile runs, **Then** it succeeds and names the
   words of both parts and what still has them.
2. **Given** a song without words, **When** it is compiled over, **Then** the output is as before.

### Edge Cases

- The track of a locked note is gone and the note is in another one: refused.
- `--project` writes over the base file: the message doesn't promise that the base still has the words.
- A step that unlocks a note: that note isn't held, as for every other lock.
- A locked note that also has another value is named as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A locked note that is not in its own track in the new song MUST count as a lock violation on every way that asks the lock check.
- **FR-002**: The refusal MUST name the note, its track, its bar and the track it would move to.
- **FR-003**: Renaming or reordering tracks MUST NOT count as moving a note.
- **FR-004**: `mgl compile --base` and the MCP compile, on a song and on an opened project, MUST name the fitted words that the new song lacks
  and what still has them.
- **FR-005**: Songs without locked notes and without fitted words MUST keep their bytes, and their commands the same output.
- **FR-006**: Both faults MUST turn a test red when they are planted: a locked note looked up in every track, and words not named.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 accepted changes that put a locked note into another track, over the three ways of US1 scenario 1.
- **SC-002**: 0 refused changes that only rename or reorder tracks.
- **SC-003**: The dropped words are named on 3 of 3 targets: command line, MCP song, MCP opened project.

## Assumptions

- Depends on MG-4123 (fitted words). MG-4818 uses the same place for the words of a refusal; neither needs the other.
- A person who wants to move the note unlocks it first.
