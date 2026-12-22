# Feature Specification: Musician interactions with the song workspace (hear conflict sides, duplicate copies, onset locks, empty lists)

**Feature Branch**: `feat/spec-ahead-4`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1625 (CAP-0226, AC-1..AC-4)

**On main today**:
- AC-1: the conflict view (MG-385) shows each side of a conflict as text only; nothing lets the person hear the sides.
- AC-2: the workspace library (MG-334, MG-2214) keeps the facts of each location of an identity found in several places,
  and `library resolve` reports "ambiguous" with the candidate paths only; nothing offers the person a choice between
  treating the second location as a copy or relinking the library to it.
- AC-3: already met in substance by MG-1559 time locks (a time lock protects note start and length and accepts pitch
  changes; test backlog.cap_0192.ac06_time_and_edit_locks). This feature adds only the AC's own test, which also checks
  that every onset stays where it was.
- AC-4: the Library panel's empty state always says no songs are stored, also when songs exist and only the search
  finds nothing.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Which sound does the audition use? â†’ A: The built-in offline renderer the loop audition (MG-1427) already uses; no
  sound font download, no device needed for the test; the studio plays the rendering through its existing player
- Q: Does "keep as a separate copy" give the copy a new identity? â†’ A: No: that would rewrite a workspace. The library
  only records both locations (ambiguous, MG-2214 facts); giving a copy its own identity stays a later feature
- Q: Where is the copy/relink choice offered outside the studio? â†’ A: On the workspace command line: `library resolve`
  shows each location's facts when ambiguous, and `library relink ID PATH` applies the relink; keep-copy is the default
  state, so it needs no command

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear each side of a conflict before choosing (Priority: P1)

A musician merging a draft into the song meets a conflict (the same note changed on both sides). Before choosing,
they play the current side and the incoming side (and the common earlier version when it exists) over the same bars.

**Independent Test**: a staged merge with one note conflict; each side is rendered over the same bars; the renderings
differ; nothing is written to the workspace.

**Acceptance Scenarios**:
1. **Given** a note conflict at bar 3, **When** the person asks to hear each side, **Then** every side plays the same
   bars (the bars holding the item on any side, with one bar before and after) and only the conflicting item differs.
2. **Given** a conflict about the plan or a lock (nothing to hear), **When** the person asks to hear it, **Then** they
   are told that this conflict has no sound and why.
3. **Given** the person has heard the sides, **When** they resolve and commit, **Then** the merge is the same as it would
   be without the audition.

### User Story 2 - See both copies' details before choosing copy or relink (Priority: P2)

A musician opens a song workspace whose identity the library already knows at another location that still holds it.
Before anything changes, they see each copy's newest version number, number of versions and branches and last edit
time, and then choose "keep as a separate copy" or "relink the library to this location".

**Independent Test**: library with an identity at path A; a sighting of the same identity at path B; the choice view
lists both locations with their facts; relink moves the library entry to B; keep-copy records both; neither changes
any workspace.

**Acceptance Scenarios**:
1. **Given** the same identity at A and B, **When** B is opened, **Then** the details of A and B are shown before any
   choice and the library entry is unchanged until the person chooses.
2. **Given** the details, **When** the person chooses relink, **Then** the library points to B and says so; **When**
   they choose keep as copy, **Then** the library lists both locations.
3. **Given** the old location no longer holds the identity, **When** B is opened, **Then** this is a move (MG-334), not
   a duplicate, and no choice is asked.

### User Story 3 - Change pitch under an onset lock (Priority: P2)

With note onsets locked in a region (a time lock), the musician changes a note's pitch: the change applies and every
onset in the song stays where it was.

**Acceptance Scenarios**:
1. **Given** a time lock over bars 1-4, **When** a locked note's pitch is raised 2 semitones, **Then** the edit is stored
   and every note keeps its start and length.

### User Story 4 - Tell an empty library from an empty search (Priority: P3)

**Acceptance Scenarios**:
1. **Given** no songs, **When** the library is shown, **Then** it says no songs are stored and offers New song.
2. **Given** songs but a search that matches none, **When** the library is shown, **Then** it says nothing matches the
   search text and offers to clear the search.

### Edge Cases

- A conflict whose item is absent on one side (deleted there): that side plays the bars without the item.
- A conflict on a whole track header (instrument): each side plays the track's first 8 bars that hold notes.
- A song too long to render: the audition is refused with the render limit, the merge is unchanged.
- A duplicate where one location cannot be read: shown as unreadable with its error; relink to it is refused.
- Classic `.mgproj` songs: hand edits there skipped region locks until MG-3928, so AC-3 covers workspace songs and,
  once MG-3928 is merged, classic songs through the same edit path.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every conflict of a staged merge that has sound (note, chord, section, track), the person MUST be
  able to hear the current side, the incoming side and, when the base exists and taking it is an allowed choice for
  that conflict, the base side, all over the same bars.
- **FR-002**: The bars MUST be those spanning the conflicting item on every side, with one bar before and one after,
  clamped to the song; a track conflict uses the first 8 bars that hold notes of that track on any side.
- **FR-003**: Each side MUST be the merged candidate with only this conflict's choice set to that side; other conflicts
  stay at the current side. The audition MUST NOT write anything or change the staged merge.
- **FR-004**: Conflicts without sound (plan, intent constraint, lock) MUST say "This conflict has no sound to play"
  with the reason.
- **FR-005**: When an opened location holds an identity that the library knows at another location that still holds
  it, the person MUST see, for each location, the path, the newest version number, the number of versions and branches
  and the last edit time, before any choice is applied.
- **FR-006**: The choices MUST be "keep as a separate copy" (the library lists both locations) and "relink" (the
  library's location for the identity becomes the opened one). Neither changes any workspace. Nothing is chosen
  without the person.
- **FR-007**: With a time lock over a region, a pitch change of a protected note MUST be stored and every note's start
  and length MUST stay unchanged.
- **FR-008**: The library MUST show different empty states: no songs stored (next action New song) and no matches
  for the search text (names the text; next action clear the search).

### Key Entities

- **Conflict audition**: the shared bars and one rendering per side (current, incoming, base when present), or the
  reason there is nothing to hear.
- **Duplicate choice**: the identity, the facts per location, and the two choices.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted merge, 3 of 3 sides play exactly the same bars and the current and incoming renderings
  differ; the staged merge is byte-identical before and after.
- **SC-002**: In the planted library, both locations' 4 facts are shown before the choice; after relink the library
  points to the new location; after keep-copy it lists 2 locations; both workspaces are unchanged.
- **SC-003**: Under a time lock, 1 pitch change is stored and 100% of onsets and lengths are unchanged.
- **SC-004**: The two empty states have different texts and different next actions.
- **SC-005**: The studio parts (play buttons in the merge dialog, the copy/relink dialog, the library empty state)
  are delivered by the studio window slot on the same Qt-free models.

## Assumptions

- Offline; no provider calls or spend; no metric registry rows; no metric meaning changes.
- Song kinds: workspace songs for AC-1, AC-2 and AC-4; AC-3 for workspace songs and, after MG-3928, classic songs.
- Stored songs and library files replay unchanged; a library file without the new fields loads as before.
- No real artist or song names in fixtures.
