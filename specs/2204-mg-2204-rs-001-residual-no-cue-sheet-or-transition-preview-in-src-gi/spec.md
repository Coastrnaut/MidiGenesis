# Feature Specification: Album transition preview and cue sheet (MG-2204)

**Feature Branch**: `feat/g-album-runs`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2204 (source CAP-0563, RS-001 residual): "For an album, the musician can preview the transition between any two
consecutive songs (the end of one into the start of the next) and export a cue sheet listing each song's order, start time, length and
gap." Named test: `backlog.cap_0563.ac01_album_cue_sheet_and_transition_preview`; it fails when no transition preview is offered and no
cue sheet is written.

Terms used below:

- **Album order**: the order of the album's tracks as stored in the workspace album.
- **Song length**: the time from the start of a song to the end of its last sounding note, read through the song's own tempo changes.
  Trailing silence after the last note does not count.
- **Gap**: the silence placed after a song and before the next one. The last song has a gap of 0.
- **Start time**: the time at which a song begins when the album is played in album order with its gaps; the first song starts at 0.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Which version of each song do the cue sheet and the transition use? → A: The song version that `studio album export` writes for that
  track (the head of the track's song branch), so the cue sheet matches the exported album files.
- Q: How are titles with commas or quotes written in the plain table? → A: Standard CSV quoting: a field with a comma, quote or line break
  is put in double quotes and its quotes are doubled; lines end with LF.
- Q: What happens when both songs use the drum channel? → A: Drums stay on the drum channel; when the two drum kits differ, the second
  part's kit is sent again where that part starts.
- Q: Which exit codes do the refusals use? → A: The existing ones: usage errors (`studio.usage.*`) exit 2, no album (`ws.album.none`) exits 7,
  a track without a song (`ws.album.cue_track`) exits 5 like other album validation errors, output errors as the other export commands.
- Q: Is the transition shown in the album check or the album export? → A: No. Both are separate commands; existing commands keep their
  output.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export a cue sheet of the album (Priority: P1)

A musician has put songs on an album and ordered them. Before handing the album to a mastering engineer or a DAW, they export a cue sheet:
one row per song, in album order, with the song's position, title, start time, length and the gap after it.

**Why this priority**: the cue sheet is the record a person needs to assemble the album; without it the timing has to be worked out by hand.

**Independent Test**: make an album of three songs with known lengths, export the cue sheet with a 2-second gap and check every start time
against the lengths and gaps.

**Acceptance Scenarios**:

1. **Given** an album of three songs of known length, **When** the musician exports the cue sheet with no gap option, **Then** the sheet
   lists the three songs in album order with positions 1-3, the first start is 0, each later start is the previous start plus the previous
   length plus the previous gap, every gap except the last is 2 seconds and the last gap is 0.
2. **Given** the same album, **When** the musician gives one gap for the whole album, **Then** that gap is used after every song except
   the last.
3. **Given** the same album, **When** the musician gives one gap per transition, **Then** each gap is used after its own song; a list with
   the wrong number of values, or a negative or non-number value, is refused and nothing is written.
4. **Given** an export, **Then** two files are written: a machine-readable sheet and a plain table that a spreadsheet opens, plus a manifest
   with the size and checksum of each file; running the export twice gives the same bytes.
5. **Given** an album with a planned track that has no song yet, **When** the cue sheet is asked for, **Then** it is refused with a message
   naming that track, because its length is not known, and nothing is written.
6. **Given** a workspace without an album, **When** the cue sheet is asked for, **Then** it is refused as "no album".

---

### User Story 2 - Preview the transition between two consecutive songs (Priority: P1)

A musician wants to hear how one song ends into the next: the last seconds of song N, the gap, then the first seconds of song N+1, as one
short file they can open in a DAW or play.

**Why this priority**: the transition is where an album order succeeds or fails; hearing it without assembling the album saves a full
render.

**Independent Test**: make an album of two songs with notes at known times, ask for the transition from song 1 and check which notes are
in the file and when they sound.

**Acceptance Scenarios**:

1. **Given** an album with songs 1 and 2, **When** the musician asks for the transition from song 1, **Then** one MIDI file is written that
   holds the notes of the last 15 seconds of song 1 (default), then the gap, then the notes of the first 15 seconds of song 2 (default),
   each at its own time; a note that starts inside the window keeps its start, and a note that crosses a window edge is cut at the edge.
2. **Given** the same album, **When** the musician sets the tail length, the head length and the gap, **Then** the file follows them.
3. **Given** a song shorter than the tail or head length, **Then** the whole song is used.
4. **Given** the same transition, **When** the musician also asks for a sound file, **Then** a WAV made with the built-in sounds is written
   beside the MIDI file.
5. **Given** a position that is not a song with a next song (0, the last position, or a number past the end), **Then** the request is
   refused and nothing is written; the same holds when either song has no song yet.
6. **Given** a transition file, **Then** a short report says which songs and which time ranges it holds, where song N+1 starts in the file,
   and the tempo each part started at; asking twice gives the same bytes.

---

### User Story 3 - Nothing else changes (Priority: P2)

Exporting a cue sheet or a transition never changes the album, the songs or any other export.

**Independent Test**: hash the album and its songs before and after both commands; run the existing album tests unchanged.

**Acceptance Scenarios**:

1. **Given** an album, **When** both commands run, **Then** the album revision and every song version are unchanged.
2. **Given** the existing album commands and their golden files, **Then** their output is byte-identical to before.

### Edge Cases

- A song with no notes has length 0; it is still listed in the cue sheet.
- An album with one song: the cue sheet has one row with start 0 and gap 0; no transition exists.
- An empty album: the cue sheet has no rows; no transition exists.
- Two songs that use the same MIDI channel with different sounds: each part of the transition plays with its own sound.
- An output file that already exists is not replaced unless the musician asks to overwrite; the output folder must exist and must not be
  inside the project.
- A tail, head or gap outside 0-600 seconds (tail and head above 0) is refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command `studio album cue-sheet` MUST list every track of the chosen album revision (default the head) in album
  order with position (1-based), track id, title, start time, length and gap, and write the sheet to an output folder.
- **FR-002**: Song length MUST be the time of the latest note end of the song, read through its tempo map; a song without notes has length 0.
- **FR-003**: The gap after each song MUST come from one album-wide value (default 2 seconds) or from a list with exactly one value per
  transition; the last song's gap MUST be 0. Each value MUST be a number from 0 to 600 seconds; any other value, a list of the
  wrong length or both options together are refused with `studio.usage.gap` (exit 2) and nothing is written.
- **FR-004**: Start times MUST be the sum of all earlier lengths and gaps; times MUST be written in seconds with millisecond precision and as
  `H:MM:SS.mmm`.
- **FR-005**: The cue sheet MUST be written as `album.cues.json` (schema `mg.album.cue_sheet/1`) and `album.cues.csv` (header row, one row per
  song, standard CSV quoting, LF line ends), with an export manifest that names both files with size and SHA-256 and no time stamp or
  path. Each song's version is the one `studio album export` writes for that track.
- **FR-006**: A track without a song version MUST make the cue sheet refuse with code `ws.album.cue_track` (exit 5), naming the track; no
  file is written.
- **FR-007**: The studio command `studio album transition --from N` MUST write one MIDI file holding the notes of song N in its last T seconds
  (`--tail`, default 15), then a silence of the gap (`--gap`, default 2), then the notes of song N+1 in its first H seconds (`--head`,
  default 15). Notes keep their pitch, velocity and time inside their window; notes crossing a window edge are cut at the edge; notes of
  length 0 after cutting are dropped. Tail and head MUST be above 0 and at most 600 seconds (else `studio.usage.window`, exit 2); the gap
  follows FR-003.
- **FR-008**: Each part of the transition MUST keep its tempo changes inside its window (the tempo in force at the window start is placed at
  the part's start), so bars in a DAW follow the songs.
- **FR-009**: Each part MUST play with its own sounds: each track keeps its program and channel when no earlier track of the file uses that
  channel with another program; otherwise it gets a free channel, and when none is free its program is sent again where its part starts.
  Drum tracks stay on the drum channel and their kit is sent again where the second part starts when the kits differ.
  Controller values in force at the window start (volume, pan and the like) MUST be placed at the part's start.
- **FR-010**: With `--wav` the transition MUST also be rendered with the built-in sounds as a WAV file beside the MIDI file.
- **FR-011**: The transition report MUST name both tracks, the time range taken from each song, the time at which song N+1 starts in the
  file, the gap and the start tempo of each part, and the files written with size and SHA-256.
- **FR-012**: `--from` MUST be a position from 1 to the number of tracks minus 1; otherwise the command is refused with `studio.usage.from`.
  A missing song version is refused with `ws.album.cue_track`. Usage refusals exit 2, `ws.album.cue_track` exits 5 and `ws.album.none` exits 7, as in the other album
  commands.
- **FR-013**: Both commands MUST read only; they MUST NOT change the album, any song or any existing file unless `--overwrite` is given, and
  MUST refuse an output folder inside the project.
- **FR-014**: Both commands MUST run offline: no provider, no network, no other process. The work is in the Qt-free core.
- **FR-015**: Both commands MUST be listed in the studio command catalogue with their options, outputs and examples, and in the generated
  interface index.
- **FR-016**: Repeated runs on the same album revision and options MUST give byte-identical files.

### Key Entities

- **Cue sheet**: album revision, gap rule, and one row per song (position, id, title, start, length, gap); a total running time.
- **Transition preview**: the two songs (positions, ids, titles), the windows taken (from, to in each song's own seconds), the gap, the start of
  the second part in the file, and the file itself.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a fixture album of three songs, every start time in the cue sheet equals the sum of earlier lengths and gaps to the
  millisecond, and the last gap is 0.
- **SC-002**: For a fixture transition, 100% of the notes inside the two windows are in the file, no note outside them is, and each note
  sounds within one tick of its expected time.
- **SC-003**: The album, its songs and every existing golden file are byte-identical before and after.
- **SC-004**: The named test `backlog.cap_0563.ac01_album_cue_sheet_and_transition_preview` fails on a planted build with no transition
  preview or no cue sheet, and passes on this feature.
- **SC-005**: Two runs with the same inputs give byte-identical outputs.

## Assumptions

- The musician uses the studio command line (the same commands the workspace exposes); a window in the studio app is not part of this
  feature (reversible lead default; it can be added under its own id).
- The gap is an export option, not stored in the album, so stored albums keep their bytes.
- The built-in sounds are good enough for a preview; a DAW render is out of scope.
- Default tail and head of 15 seconds and gap of 2 seconds are reversible defaults.
