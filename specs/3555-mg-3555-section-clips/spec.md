# Feature Specification: Section clips by command and in the window

**Feature Branch**: `feat/b1000-export-2-next`

**Created**: 2026-12-13

**Status**: Draft

**Input**: MG-3555: A musician asks for the sections of a song as separate MIDI clips, by command and in the window. Today the program can make such clips, but no
command and no window asks for them.

## Clarifications

### Session 2026-12-13

Answered with documented, reversible defaults (no owner question needed).

- Q: Can the guided export write clips and nothing else? → A: Yes. Then only the clip files are listed and written, without `stems.json`.
- Q: What happens with a section of zero bars when all sections are asked for? → A: It is passed over, and asking for it by name is refused. A song whose sections
  all have zero bars counts as one without sections.
- Q: What does a section in which no track plays give? → A: A clip without files. It is listed in `stems.json` and in the import checklist.
- Q: Does a dry run of `studio export` check the clips? → A: Yes, with the same refusals as the export.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Clips by command (Priority: P1)

A musician works with clips in a DAW. They export a song for the DAW and ask for its sections too. Beside the song file and the track files they get one folder per
section, with one MIDI file per track.

**Why this priority**: it makes the clips reachable at all.

**Independent Test**: export a song with three sections and ask for all clips; read the files with the independent MIDI reader.

**Acceptance Scenarios**:

1. **Given** a song with the sections intro, chorus and outro, **When** `midi-export` runs with `--clips all`, **Then** the export holds one folder for each of the
   three sections, and each clip has the length of its section.
2. **Given** a song in which the section chorus comes twice, **When** all clips are asked for, **Then** there are two folders, `chorus` and `chorus 2`, in song order.
3. **Given** the same song, **When** `--clips "chorus 2,hook=3-4"` is given, **Then** the export holds the second chorus and bars 3 to 4 under the name hook, and no
   other clip.
4. **Given** a name that is no section, **When** the export is asked for, **Then** it is refused, the message lists the names that can be used, and nothing is written.
5. **Given** the option is not used, **When** the song is exported, **Then** every file is the same as before this feature, byte for byte.

### User Story 2 - Clips in the window (Priority: P2)

A musician opens the guided export, ticks "One folder of clips per section" and sees the clip files in the list before anything is written.

**Why this priority**: many musicians never use a command.

**Independent Test**: tick the box in the guided export of a song with sections; compare the list with the written files and with those of `midi-export --clips all`.

**Acceptance Scenarios**:

1. **Given** a song with sections, **When** the box is ticked, **Then** the list names every clip file, and the export writes exactly the listed files.
2. **Given** a song without sections, **When** the guided export is open, **Then** the box cannot be ticked, and its tooltip says why.
3. **Given** the box was ticked in the last export, **When** the guided export is opened again, **Then** it is still ticked.
4. **Given** clip files of an earlier export in the same folder, **When** the export runs again, **Then** they are marked "will be replaced" and replaced only after the
   person agrees.

### User Story 3 - Clips of a stored version (Priority: P3)

A musician exports a stored version of a song with `studio export --format production` and gets the same clips as with `midi-export`.

**Why this priority**: both commands promise the same folder.

**Independent Test**: run both commands with the same song and the same clips; the two folders are equal.

**Acceptance Scenarios**:

1. **Given** a song with sections, **When** both commands are asked for the same clips, **Then** the two folders hold the same files with the same bytes.
2. **Given** another format than production, **When** clips are asked for, **Then** the command is refused as a usage error and nothing is written.

### Edge Cases

- A song without sections: `--clips all` is refused and says that the song has no sections; a bar range still works.
- A section without a name: it is called `section`, and numbered when there are more.
- Names that differ only in capital letters or in characters that a file name cannot hold: the later one gets a number, so that no folder is used twice.
- The numbered name is already the name of another section: that section keeps its name, and the next free number is used.
- An item that is the name of a section and could also be read as a bar range (a section called `a=1-2`): the section is meant.
- The song changes while the guided export is open: the list and the box follow the song when the list is made again, and an export that finds other files than the
  listed ones writes nothing, as it does already.
- The same clip twice in one list: refused.
- A bar range outside the song, or one that ends before it starts: refused with the bars named.
- A section that is called `all`: the word `all` still means all sections; the clips of that section are asked for with a bar range.
- A section whose name holds a comma: it cannot be named in a list; `all` or a bar range reaches it.
- A track without any event in the section: no file for it; `stems.json` lists the track as empty.
- A section of zero bars: `all` passes it over.
- A section in which no track plays: a clip without files, listed in `stems.json` and in the import checklist.
- Muted tracks are left out of the clips when they are left out of the export.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midi-export` and `studio export --format production` MUST accept `--clips` with the word `all` or a comma-separated list of section names and bar ranges
  in the form `NAME=FIRST-LAST` (bars counted from 1, both included).
- **FR-002**: `all` MUST give one clip per section, in song order.
- **FR-003**: Sections whose names would give the same folder MUST be told apart by a number from 2 on, in song order, and the same numbered names MUST be accepted in
  a list.
- **FR-004**: An item that is neither a section nor a bar range, a range outside the song, and a name used twice MUST be refused with `production.clip_range`
  (`midi-export`: exit 5; also with `--preview` and in a dry run of `studio export`), a message that names the item, and no file written. For an unknown name the message MUST list the names that can be used.
- **FR-005**: An empty list or an empty item MUST be refused as a usage error (exit 2). `studio export` MUST also refuse `--clips` with another format than
  production (exit 2).
- **FR-006**: `midi-export --preview` with `--clips` MUST list every clip with its name, its bars, the number of its files and its folder, and write nothing.
- **FR-007**: `midi-export` MUST say in its result line how many clips it wrote, only when clips were asked for.
- **FR-008**: The guided export MUST offer one box for a clip of every section, off by default, remembered after an export, and not available for a song without
  sections. It MUST be reachable with the keyboard, with a letter of its own, and have a spoken name.
- **FR-009**: The guided export MUST list every clip file before anything is written and write exactly the listed ones, also when
  the clips are the only thing ticked.
- **FR-010**: The clips MUST be the same, byte for byte, whichever of the three ways they are asked for with the same song and options.
- **FR-011**: Without the option or the box every exported file and every printed line MUST stay as it is, byte for byte.
- **FR-012**: The song itself MUST NOT change, and nothing MUST be sent anywhere.

### Key Entities

- **Clip**: a range of whole bars of the song with a name; one folder with one MIDI file per track that has an event in it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a song with three sections, one command gives three clip folders.
- **SC-002**: 100% of the files written by the guided export are in the list that was shown.
- **SC-003**: After each refused request, 0 files are written.
- **SC-004**: 100% of the files of an export without clips are equal to those from before this feature.

## Assumptions

- What a clip holds, how it starts and how notes that cross its edges are treated is decided already (MG-1040, MG-3481) and does not change.
- The window offers all sections or none. A choice of single sections or of bars is made by command.
- The quick export in the File menu and the exports to lanes keep their content.
- No claim is made about how a DAW treats the clips.
