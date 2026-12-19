# Feature Specification: Motif discovery that finds untagged repeats and leaves ostinatos out

**Feature Branch**: `feat/w1-g023-studio-song-cli`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1648 AC-1: Motif discovery finds a literal repeat that was not tagged, and does not flag an ostinato as a
motif. Test `backlog.cap_0234.ac01_untagged_motif_found_ostinato_not` [fail: The ostinato is reported as a motif.]

## Clarifications

### Session 2026-12-18

Resolved by the agent with documented defaults (never asked; reversible).

- Q: Does a repeat count when it is in another part? → A: No. Figures are compared within one part only; the same
  figure in two parts is two separate findings (each needs its own two places).
- Q: Which figure is reported when several lengths repeat at the same places? → A: The longest (up to 8 notes); shorter
  figures inside its places are not listed (FR-005).
- Q: Is an ostinato whose notes carry a motif tag still an ostinato? → A: Yes. A back-to-back run of three or more is an
  ostinato whatever its tags; its `tagged` field shows the tag, and it is never listed as a motif.
- Q: Is a figure that occurs inside an ostinato run and once more elsewhere a motif? → A: Only when it has at least two
  places outside every ostinato run; places inside a run are not counted (FR-005).
- Q: What does the command take and refuse? → A: `--track N` (a pitched part) and `--branch`; any other request
  parameter is refused with exit 2 (`studio.usage.params`), and a missing or unpitched track with exit 2
  (`studio.usage.track`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find the motifs a song really repeats (Priority: P1)

A musician imports or writes a song whose notes carry no motif tags and asks which figures it repeats. The answer lists
each figure that comes back literally (same pitches, same rhythm) at separate places in a part, with every place it
occurs, whether its notes were tagged, and where. A figure that only repeats back to back as an accompaniment pattern
(an ostinato) is listed apart as an ostinato and never as a motif.

**Why this priority**: today only tagged notes count as motif material, so an imported song shows no motifs at all, and
a naive repeat search would call every drum-like or arpeggio pattern a motif.

**Independent Test**: a planted part holds a five-note figure twice, far apart, untagged, and a four-note pattern played
six times back to back; discovery lists the five-note figure as an untagged motif with its two places, and lists the
pattern only as an ostinato.

**Acceptance Scenarios**:

1. **Given** a part where a figure of at least four notes returns literally at a separate place and no note is tagged,
   **When** motifs are discovered, **Then** the figure is listed as a motif with both places (bar.beat.tick and note ids)
   and `tagged: false`.
2. **Given** a part where a figure repeats three or more times back to back, **When** motifs are discovered, **Then** it
   is listed under ostinatos with the length of its run, and no place inside that run is counted for any motif.
3. **Given** the same figure transposed or with a changed rhythm at its second place, **When** motifs are discovered,
   **Then** it is not listed (only literal repeats count).
4. **Given** a motif whose notes are tagged, **When** motifs are discovered, **Then** it is listed with `tagged: true`.

### Edge Cases

- A part with fewer notes than the shortest figure: no motifs and no ostinatos.
- A figure that repeats exactly twice back to back (A A) and nowhere else: a motif, not an ostinato (an ostinato needs
  three or more back-to-back statements).
- A longer motif contains shorter repeating figures with the same places: only the longest is listed.
- Drums and percussion parts are not searched (their patterns are rhythm, not melody).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command line MUST offer a read-only command that discovers motifs in the pitched parts of a
  song, or in one part chosen with `--track N`.
- **FR-002**: A figure is 4 to 8 consecutive notes of a part's melody line (its highest note at each start); two places
  hold the same figure only when pitches, onset offsets and durations are all equal (a literal repeat).
- **FR-003**: A figure with two or more places that do not overlap MUST be listed as a motif, whether its notes are
  tagged or not, with each place's start, position, end and note ids, and `tagged` true only when every note of a place
  carries a motif tag; the
  motif's own `tagged` is true when any of its places is tagged.
- **FR-004**: A figure with a run of three or more places each starting on the note right after the previous place
  MUST be listed as an ostinato (with its run length and span) and MUST NOT be listed as a motif.
- **FR-005**: Places that lie wholly inside an already listed longer motif or an ostinato run MUST NOT be counted again
  for a shorter or shifted figure.
- **FR-007**: A `--track` that does not exist or is not pitched MUST be refused with exit 2 and the code
  `studio.usage.track`; any other request parameter with exit 2 and `studio.usage.params`.
- **FR-006**: The command MUST make no change to the song or workspace and contact nothing; the same song gives the same
  bytes.

### Key Entities

- **Figure**: pitches, onset offsets and durations of 4 to 8 consecutive melody notes.
- **Place**: where a figure occurs: track, start tick, position, end tick, note ids, tagged.
- **Motif**: a figure with two or more counted places.
- **Ostinato**: a figure with a back-to-back run of three or more places.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted song, the untagged five-note figure is found with 2 of 2 places.
- **SC-002**: 0 motifs are listed whose places lie inside the planted ostinato run; the ostinato is listed once.
- **SC-003**: A transposed or re-timed second statement yields 0 motifs.

## Assumptions

- Literal means exact pitch and timing in ticks; transposed or varied restatements are a separate measure (MG-1884..1886
  research items) and are not reported here.
- The figure length range 4 to 8 notes is a fixed default; it is printed in the result so a reader knows it.
- Size: a song of a few thousand melody notes per part is searched in well under a second on the development machine
  (one pass per figure length); no limit is placed on song length.
- No quality claim: a found motif is a description of the notes, not a judgement.
