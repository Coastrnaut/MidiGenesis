# Feature Specification: A song exported by MidiGenesis is read back with its own track roles (MG-4177)

**Feature Branch**: `fix/mg-4177-import-role-from-own-names` (worked on `fix/mg-4177-import-roles`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4177 (research RP-221/399/543/729, 2026-12-22): for a track with notes, the MIDI import takes the role
from a song mark and otherwise guesses it from channel and program; programs 80 to 87 become a lead whatever the track
is called. MidiGenesis's own arpeggio sound is program 81, so an exported arpeggio track comes back as a lead and the
melody measures of the re-imported song mix both. The track name is read today only for an empty lane (MG-3581).
Dependencies: MG-3974 (pending: the import says which roles were guessed), MG-3556 (the person's own import reads
more than the other readers), MG-1532 (song marks), MG-3581 (empty lanes).

## Clarifications

### Session 2026-12-22

Lead decisions (reversible; the design was sent to the lead and approved: "program_v1 stays the default everywhere,
names_v2 only for the person's own import in the studio").

- Q: Which readers read roles from track names? → A: Only the person's own import in the studio window (File > Import
  MIDI). Every other reader keeps today's reading by its version, `program_v1`, so recorded results stay as they are.
- Q: What does a name "say"? → A: A track name says a role when, ignoring upper and lower case and spaces at either end,
  it is one of the 13 role names (drums, bass, piano, lead, pad, strings, arpeggio, guitar, winds, brass, chords,
  percussion, other), alone or followed by one space, `_` or `-` and a number of 1 to 3 digits ("Arpeggio", "LEAD",
  "pad 2", "bass_1"). Short forms such as "ARP" or "MEL" say nothing: a song text may call a lead track ARP.
- Q: What does AC-2's "MG-3974 still says which roles were guessed" mean while MG-3974 has no code? → A: The import
  keeps, for every track, whether its role came from its name, so MG-3974 can report the others as guessed (lead's
  ruling). The studio window's import message already names the tracks whose role came from their name.
- Q: A name says one role and the song mark says another? → A: The mark is kept and nothing is said.
- Q: On channel 10? → A: Only the names drums and percussion are used there; any other name leaves the drum track as
  it is read today.
- Q: What exactly does the import message add? → A: One sentence at the end, only when at least one track took its role
  from its name: " Roles from track names: <track> (<role>), <track> (<role>)." in track order, with the song's track
  names (after the import's own " chN" suffix) and role names as the role list writes them.
- Q: Does the song or its history record which reading was used? → A: No. The song, its saved file and its history hold
  nothing new; under `program_v1` they are byte for byte today's, and under `names_v2` only the roles differ.
- Q: Does the import preview (shown before the song opens) read with the same rule? → A: Yes: the preview and the import
  read the file once with the same options, so the preview shows the roles the import will give; the preview's text
  gains nothing (its line comes with MG-3974).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My own song comes back with its roles (Priority: P1)

A person exports a song from MidiGenesis without song marks (the default) and later imports that MIDI file in the studio
window. Each track whose name is a role name comes back with that role, whatever its instrument: the arpeggio stays an
arpeggio, the pad stays a pad. The import message names those tracks.

**Why this priority**: a wrong role changes every melody, harmony and arrangement measure of the song and what the
studio offers for that track; the person cannot see why.

**Independent Test**: in the studio window, offscreen, File > Import MIDI of a file with tracks named "arpeggio",
"Lead", "PAD 2", "bass" and "percussion" whose instruments would give other roles; every track has the role its name
says, and the message names them.

**Acceptance Scenarios**:

1. **Given** a MIDI file whose track "arpeggio" plays program 81 (which alone reads as a lead), **When** the person
   imports it in the studio window, **Then** the track's role is arpeggio.
2. **Given** a file with one track per role, each named after its role and each with an instrument that alone reads as
   another role, **When** the person imports it, **Then** every track has the role its name says, for all 13 roles.
3. **Given** that import, **When** it finishes, **Then** the message names each track whose role came from its name.
4. **Given** a file with song marks whose mark gives a track another role than its name, **When** the person imports it,
   **Then** the track has the marked role and the message names nothing for it.

---

### User Story 2 - Other files are read as before (Priority: P1)

A person imports a MIDI file from another program whose track names are not role names ("Synth 1", "Vox", "ARP").
Nothing changes: each role is guessed from channel and instrument as today, and the import still knows that it guessed.

**Why this priority**: the change must not move the roles of foreign files or of any recorded result.

**Independent Test**: the same file read with today's reading and with the new one gives the same song, byte for byte,
when no track name is a role name.

**Acceptance Scenarios**:

1. **Given** a file whose track names are not role names, **When** it is imported in the studio window, **Then** every
   role is the one today's reading gives and no track is named in the message.
2. **Given** any file, **When** any reader other than the studio window's import reads it, **Then** the song is the one
   today's reading gives, also when its track names are role names.

---

### User Story 3 - The drum track stays the drum track (Priority: P2)

A file plays drums on channel 10 on a track named for another role (for example "lead" or "bass"). It comes back as the
drum track. A track named "percussion" on channel 10 comes back as percussion.

**Why this priority**: channel 10 is the drum channel in General MIDI; a name must not turn drums into a melody part.

**Independent Test**: import, in the studio window, a file with a channel 10 track named "lead" and one named
"percussion"; the first is drums, the second percussion.

**Acceptance Scenarios**:

1. **Given** a channel 10 track named "lead", **When** it is imported, **Then** its role is drums and the message does
   not name it.
2. **Given** a channel 10 track named "percussion", **When** it is imported, **Then** its role is percussion.

---

### Edge Cases

- A name with a role word inside other words ("Lead Guitar", "bassline") says nothing.
- A name with a number of four digits or more ("pad 2024"), or two separators ("pad - 2"), says nothing.
- One file track that plays on several channels becomes several song tracks named "<name> chN"; each takes the role the
  file track's name says (subject to the channel 10 rule).
- Assigning a bass by register (MG-2234: no bass program, one low line) does not move a track whose role came from its
  name; it may still pick another track.
- An empty lane (MG-3581) keeps its own reading.
- A name that says "other" gives the role other.
- An empty name, or a name with letters outside A to Z (for example "Bäss"), says nothing.
- A damaged file that the person opens anyway (MG-1604) is read with the same reading.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The import MUST have two role readings named by version: `program_v1`, today's reading (song mark, else
  channel and instrument), and `names_v2` (song mark, else the role the track name says, else today's reading).
- **FR-002**: `program_v1` MUST be the reading of every reader unless it names `names_v2`. Only the studio window's
  own import command names `names_v2`: File > Import MIDI, and the Develop idea panel's import, which uses that command.
- **FR-003**: Under `names_v2` the name of the file track (as the file writes it, before the import adds " chN") MUST say
  a role exactly when, ignoring the case of the letters A to Z and spaces and tabs at either end, it is a role name,
  alone or followed by one space, `_` or `-` and 1 to 3 digits 0 to 9, and nothing else.
- **FR-004**: A song mark MUST win over the name, without a remark; such a track is not in the list of FR-006.
- **FR-005**: On channel 10, only a name that says drums or percussion MUST be used; any other name MUST leave the track
  as today's reading gives it.
- **FR-006**: The import MUST keep the list of song tracks whose role came from their name, in the order the tracks are
  created (empty under `program_v1`), for the import message and for MG-3974.
- **FR-007**: The studio window's import message MUST add, only when that list is not empty, the sentence
  " Roles from track names: <track> (<role>), ...." naming those tracks in track order with their roles, each track by the name the
  song shows for it; otherwise the message is today's.
- **FR-008**: Under `names_v2`, the assignment of a bass by register MUST NOT change a track whose role came from its
  name.
- **FR-009**: With `program_v1`, or with `names_v2` when no name says a role, the song and the report MUST be byte for
  byte what the import gives today.
- **FR-010**: The readers of recorded results MUST be listed with the reading each uses (contract), and all of them keep
  `program_v1`.
- **FR-011**: Unchanged: export bytes, the empty-lane reading (MG-3581), the instruments chosen for a role, MGL, and
  every recorded result.
- **FR-012**: The song, its saved file and its history MUST hold no record of the reading.
- **FR-013**: The studio window's import preview MUST show the roles of the same reading the import uses.

### Key Entities

- **Role reading**: the version of the rule that gives an imported track its role: `program_v1` or `names_v2`.
- **Named role**: a track whose role came from its name under `names_v2`; the import keeps the list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A studio window import of a file with one track per role, each named after its role and each with an
  instrument that alone reads as another role, gives 13 of 13 roles as named; the planted reading "instrument alone"
  gives fewer and fails the test.
- **SC-002**: For a file without role names, the song read with `names_v2` is byte for byte the song read with
  `program_v1`.
- **SC-003**: A channel 10 track named for a melodic role comes back as drums in 1 of 1 cases.
- **SC-004**: Every reader of recorded results named in the contract reads with `program_v1`; a reader that read with
  `names_v2` by default (planted) fails the test.
- **SC-005**: The import message names each named-role track, and names nothing when there is none.

## Assumptions

- The person's own exports name tracks after their roles when the song text names them so, or when a track has no name
  (the export then writes the role name). Tracks named otherwise (for example "MEL") keep today's reading; song marks
  remain the exact way to keep every role.
- Turning song marks on by default is an owner decision outside this id.
- The command line, MCP and the import preview get the named-role list through MG-3974.
