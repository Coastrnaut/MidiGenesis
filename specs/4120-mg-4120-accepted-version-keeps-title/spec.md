# Feature Specification: Accepting or merging keeps the title (MG-4120)

**Feature Branch**: `fix/draft-merge-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Research RP-220, RP-543 and RP-213; re-check of MG-1399 (C:/GIT/MidiGenesis-tmp/rechecks/MG-1399.md, G1 and G2).
The person creates a song and composes a draft from a brief that states a title ("a slow waltz titled \"Glass Harbour\"").
The draft is named "Glass Harbour". When the person accepts the draft into the song (promote, merge, or approval in the
studio), the song stays "Untitled", and so does the name inside its exported MIDI file. The merge brings the other
version's tempo, key and motifs and names what it leaves out (MG-3563), but it never looks at the title, so nothing says
that the title was lost. A new song also keeps its 4/4 metre when the accepted draft is a 6/8 jig, although an empty song
has no bar lines to protect. Predecessors MG-1399 (titles from briefs), MG-3563 (song-wide parts of a merge).

## Clarifications

### Session 2026-12-22

- Q: When the other version changed the title back to the default "Untitled", is that taken like any other title? → A: Yes. The title follows the key's rule exactly (taken when only the other version changed it, whatever the new value); a special case for the default would be a rule the person cannot see. The edge case is worded accordingly.
- Q: Is "a song without notes" judged on the current song before the merge or on the merged result? → A: On the current song before the merge (the version being merged into); the merged result always has the draft's notes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The accepted draft brings its title (Priority: P1)

The person composes "Glass Harbour" from a brief into a new song and promotes the draft into the main song. The main
song is now called "Glass Harbour", and the MIDI file they export carries that name.

**Why this priority**: the title is the first thing a person sees of a song and the name other programs show for the
file; today every accepted composition is "Untitled".

**Independent Test**: create, compose with the stated title, promote with apply, export main: the song's title and the
title inside the MIDI file are "Glass Harbour". The merge as it is today (title never looked at) leaves "Untitled".

**Acceptance Scenarios**:

1. **Given** a new song and a draft composed from a brief that states "Glass Harbour", **When** the person promotes the
   draft into the main song with apply, **Then** the main song's title is "Glass Harbour", the merge lists `title` among the
   parts it took, and the exported MIDI file names the song "Glass Harbour".
2. **Given** the same song, **When** the person merges the draft branch (merge instead of promote), **Then** the result is
   the same.
3. **Given** the draft and the song have the same title, **When** the person merges, **Then** nothing about the title is
   taken or named.

---

### User Story 2 - A title changed on both sides stays the song's and is named (Priority: P2)

The person renamed the song to "Harbour Lights" while the draft was being made; the draft carries "Glass Harbour". The
merge keeps the song's name and says that the draft's title was left out because both changed it.

**Independent Test**: the common version "Untitled", the song "Harbour Lights", the draft "Glass Harbour": the merge
keeps "Harbour Lights" and lists `title` as left out with the reason `both_changed`.

**Acceptance Scenarios**:

1. **Given** both versions changed the title differently since they parted, **When** the person previews or applies the
   merge, **Then** the song keeps its own title and `title` is named as left out with `both_changed`.

---

### User Story 3 - A part-merge keeps the title and names it (Priority: P2)

The person takes only the bass track (or bars 5 to 8) of the draft. The title is a property of the whole song, so it is not
taken by a part of it, but the person is told that it was left out.

**Independent Test**: a merge limited to one track, then one limited to a bar range: the song keeps its title and `title` is
named as left out with `outside_scope`.

**Acceptance Scenarios**:

1. **Given** only the draft changed the title, **When** the person merges one track or a bar range of it, **Then** the
   song keeps its title and `title` is named with `outside_scope`.

---

### User Story 4 - The draft itself holds its title (Priority: P2)

Before accepting, the person listens to the draft by exporting its branch. The exported file of the draft already carries
the title of the brief, so a test can tell when a draft is stored without its title.

**Independent Test**: export the draft branch after composing: the MIDI file names the song "Glass Harbour".

**Acceptance Scenarios**:

1. **Given** a draft composed from a brief with a stated title, **When** the person exports the draft branch, **Then**
   the file carries that title.

---

### User Story 5 - An empty song takes the draft's metre too (Priority: P3)

The person composes a 6/8 jig into a new, still empty song and accepts it. An empty song has no bar lines to keep, so the
jig keeps its 6/8. A song that already has notes keeps its own metre, and the draft's metre is named as left out, as today.

**Independent Test**: an empty main song in 4/4 and a 6/8 draft: after the merge the main song is in 6/8 and `metre` is
among the parts taken. The same draft merged into a main song with notes: the metre stays 4/4 and `metre` is named with
`metre_not_merged`.

**Acceptance Scenarios**:

1. **Given** the main song has no notes and only the draft changed the metre, **When** the whole draft is merged, **Then**
   the main song takes the draft's metre and `metre` is listed as taken.
2. **Given** the main song has at least one note, **When** the draft with another metre is merged, **Then** the metre is
   kept and `metre` is named with `metre_not_merged` (as today); when both changed it, with `both_changed`.
3. **Given** the main song has no notes, **When** only a part of the draft is merged, **Then** the metre is named with
   `outside_scope`.

### Edge Cases

- The draft has the default title ("Untitled") and the song has another: when the song changed it (the common version was
  "Untitled"), nothing comes from the draft; when the draft changed it back to "Untitled", that is taken like any other
  title (Clarifications).
- The draft's title differs from the song's only because the song renamed itself after the draft parted: the song's title
  stays and nothing is named (the draft did not change it).
- A song with locked music: taking the title changes no note, so a lock never stops it.
- An empty song that is not locked, but has chords or sections and no notes: it counts as without notes for the metre.
- The merge with a preview only (no apply) names the same parts and stores nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A merge of the whole song MUST take the other version's title when only the other version changed it since
  the common version, and list `title` among the parts it took.
- **FR-002**: When both versions changed the title differently, the merge MUST keep the current title and name `title` as
  left out with the reason `both_changed`.
- **FR-003**: A merge of a part of the song (chosen tracks or a bar range) MUST keep the current title and name `title` with
  `outside_scope` when the other version changed it.
- **FR-004**: The same rule MUST hold for every way of accepting a version that uses this merge: promote and merge on the
  command line, the studio's merge and approval, and MCP `song.merge` / `song.promote`.
- **FR-005**: The MIDI export of the accepted song MUST carry the title stored in the song (unchanged export rule; the
  title now reaches the song).
- **FR-006**: A merge of the whole song into a song without any note MUST take the other version's metre when only the
  other version changed it, and list `metre` as taken; otherwise the metre rule of MG-3563 holds unchanged
  (`metre_not_merged`, `both_changed`), and a part-merge names it `outside_scope`.

### Key Entities

- **Song title**: the name stored in a version of the song, written into its MIDI export.
- **Merge report**: the parts taken (`taken`) and the parts left out with a reason (`left_out`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the composed-song flow (create, compose with a stated title, promote with apply), 1 of 1 main songs and
  their exported MIDI files carry the stated title; with today's merge planted back, the title is "Untitled" (caught).
- **SC-002**: 1 of 1 merges with the title changed on both sides keep the current title and name it `both_changed`.
- **SC-003**: 2 of 2 part-merges (one track, one bar range) keep the title and name it `outside_scope`.
- **SC-004**: 1 of 1 exports of the draft branch carry the stated title.
- **SC-005**: An empty song takes the draft's 6/8 in 1 of 1 cases; a song with notes keeps 4/4 and names the metre in 1 of 1.

## Assumptions

- "Changed" is judged against the common version of the two, as for tempo and key (MG-3563).
- The title of a new song is the default "Untitled" (the workspace's own title from `create --title` is the project's name,
  not the song's); so a composed draft's title is a change made only by the draft.
- A song "without notes" is the current song, before the merge, whose tracks hold no note at all; chords, sections and
  empty tracks do not count.
- The metre rule for songs with notes stays as MG-3563 decided (bar lines of existing music).
- No MGL schema or grammar change; `theory::instrumentForTrack`, frozen hashes and paper deviations are untouched. The
  merge file is also changed by MG-4159 (another agent) in the same block; the title and metre lines sit beside its lines.
