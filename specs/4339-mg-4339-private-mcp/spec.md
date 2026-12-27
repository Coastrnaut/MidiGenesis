# Feature Specification: Connected assistants get nothing of a marked song (MG-4339)

**Feature Branch**: `spec/mg-4303-private-marks` (shared with MG-4303)

**Created**: 2026-12-23

**Status**: Approved (owner's yes of 2026-12-23 to MG-4303, stage 1)

**Input**: Part C of MG-4303: "both MCP servers give a connected assistant nothing of a song or file with private marks."

An assistant such as Claude Code can connect to MidiGenesis through two servers: one offers plan files of a folder, the other offers one song. This is route R12 of
[MG-4303](../4303-mg-4303-private-marks/spec.md); its words, codes and rules hold here.

## Clarifications

### Session 2026-12-23

- Q: May the assistant learn that a song is private? → A: Only that it isn't available. One sentence and one code for every reason, so it can't tell a marked track from a damaged mark.
- Q: Which tools stay usable while the bound song has a mark? → A: Those that hold no song, such as checking a plan text that the assistant wrote itself or the list of metrics. Everything that reads or changes the bound song is refused.
- Q: May the assistant set or remove marks through a server? → A: No. There is no such tool.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The assistant can't read a marked song (Priority: P1)

A person has connected an assistant to a song and marks a track. From then on the assistant gets nothing of this song.

**Why this priority**: an assistant reads by itself and often; the person sees no window before each read.

**Independent Test**: call every tool and resource of the running server on a marked song and search all answers for its names and notes.

**Acceptance Scenarios**:

1. **Given** the song server with a marked song, **When** each tool and resource is called, **Then** no answer or error holds a name, note, chord, count or text of the song.
2. **Given** a running connection, **When** the person sets a mark, **Then** the next call is refused without a new start of the server.
3. **Given** a song without marks, **When** the same calls are made, **Then** the answers are unchanged.
4. **Given** a refused call, **When** the person opens the local record, **Then** it shows the attempt and the real reason, without song content (FR-005).

### User Story 2 - A plan file from a marked song isn't offered (Priority: P2)

A plan file that was written from a marked song carries a fixed line. The file server neither opens it nor names it.

**Independent Test**: put one plan file with the line and one without into a folder and list and open both.

**Why this priority**: plan files are easy to forget in a project folder.

**Acceptance Scenarios**:

1. **Given** such a folder, **When** the assistant lists the plan files, **Then** only the file without the line is named.
2. **Given** the marked file's number is known, **When** it is opened, **Then** it is refused with the same sentence.
3. **Given** a session was open when the line was added, **When** a tool uses it, **Then** it is refused.

### Edge Cases

- The marks can't be read: refused.
- A tool changes the song (draft, proposal, merge): refused as well, because its answer would show the song.
- An error text of another check comes first and names a track: the private check runs before every other check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song server MUST read the present marks before each tool and resource call that uses the bound song, and MUST refuse if there is any mark or the marks can't be read (MG-4303 FR-031 to FR-033; in stage 1 everything is refused).
- **FR-002**: The file server MUST NOT open, name or describe a plan file with the fixed line, and MUST refuse a session on it.
- **FR-003**: Every refusal MUST be the same code and sentence, "This isn't available for this song.", before any other check that could name song content.
- **FR-004**: A tool that isn't known to hold no song content MUST be treated as one that does.
- **FR-005**: The local record MUST keep each refused attempt with the real reason, without song content.
- **FR-006**: Answers for songs and files without marks MUST stay unchanged.

### Key Entities

- **Tool without song content**: a tool on a short list of its own, because it works only on what the assistant sends or on the program's own lists.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the tools and resources in the running list are called on a marked song; 0 answers hold a canary word.
- **SC-002**: A mark set during a connection takes effect at the next call.
- **SC-003**: A planted fault (one tool left out of the check) makes the test fail.

## Assumptions

- An assistant that can read the person's files can read the song file itself. The public pages say so (MG-4342).
- Plan files without the fixed line that a person typed by hand carry no mark.
