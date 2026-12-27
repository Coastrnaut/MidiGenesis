# Feature Specification: A damage message names the version and its date

**Feature Branch**: `fix/history-damage`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4114 (research RP-545 and RP-457, 2026-12-22; predecessor MG-4050). "AC-1: the message names the version, its date, its label if there is one, and what is damaged, next to the hash, on the command line, in MCP and in the studio [planted: hash only] | AC-2: with several versions concerned it names the newest and the number | AC-3: codes and exit values stay as they are."

## Background (the fault, confirmed at fb5dd0b012)

When a stored object of a song no longer matches its hash, every report names only the object's 64-character hash:
`validate` and `health` print `ws.blob.corrupt <hash>` (sqlite_store.cpp:2287) or `version <id>: ws.blob.corrupt: blob <hash>
does not match its hash` (sqlite_store.cpp:222); the studio's "Could not open project: ..." and the MCP tools' errors pass
the same text on. A person cannot tell which version of their song is hurt, when it was saved, or what part of it.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: What is a version's number? → A: Its stored commit sequence number: global to the song over all branches, from 1, strictly increasing, so the same version always has the same number.
- Q: Which version is "the newest" when several use the object? → A: The one with the highest number (latest commit), whatever its branch.
- Q: Which date and which name are shown? → A: The commit date in UTC, written `YYYY-MM-DD HH:MM:SS UTC`; every name the person gave that version, in the order given, quoted; no name part when there is none.
- Q: When does a version "use" an object? → A: When the object is the version record itself or one of the parts it names (music, plan, intent constraints, locks); the part shown is the one that matches.
- Q: Which MCP replies carry the words? → A: The song tools of `midigenesis_ws_mcp --workspace DIR`, the MCP server bound to one stored song (song.info, song.read, song.history, song.export, song.propose and the granted merge tools), when the error code starts with `ws.blob.` or `ws.envelope.`. The reply's code and existing text stay; the words are appended to its message. (Corrected 2026-12-23 after the independent reading: this answer first said MCP songs are in memory only and reach stored songs through the studio tools; no MCP server calls the studio command core.)
- Q: MG-4036 (FR-008) lets the MCP server refuse a song with a version that cannot be read, before any song tool answers. Does that
  refusal carry the words? → A: Yes (lead, 2026-12-23): both refusals of the server, at its start (error stream, exit 2) and before a
  later request (error reply), end with "; CODE: message; words" when stored-object damage is the reason. Nothing is served in either.

### Session 2026-12-27

Repair of the outside reader's finding (gate 9, requirements-read.md), no question asked, no requirement changed.

- Q: When does the message of User Story 2 scenario 2 appear? → A: When a report names the object, as FR-001 and FR-002 say.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The message says which version is hurt (Priority: P1)

A person whose song has one damaged stored object runs `validate` (or opens the song in the studio, or an MCP client opens
it). Next to the hash, the message names the version (its number and id), the date it was saved, its name if the person
named it, and what part is damaged (the music, the plan, the intent constraints, the locks, or its whole version record).

**Independent Test**: plant one changed byte in a stored object used by exactly one named version; read the three places.

**Acceptance Scenarios**:

1. **Given** that song, **When** `validate DIR` runs, **Then** the problem line keeps the code and the hash and adds
   "version #N (rev_...) of <date UTC>, named '<name>', its <part>" and the exit stays 5.
2. **Given** that song, **When** the studio window opens it, **Then** the message shown names the same version,
   date, name and part beside the hash.
3. **Given** that song, **When** an MCP client reads it through `midigenesis_ws_mcp --workspace DIR` (or the `studio` command works on it with
   `--project`), **Then** its error keeps its code and adds the same words.

### User Story 2 - Several versions share the damaged object (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a damaged object used by 3 versions, **When** any of the three places of SC-001 reports it, **Then** it names the newest of them
   (number, id, date, name if any, part) and says "3 versions use it".
2. **Given** a damaged object no version uses, **When** a report names that object, **Then** the message says "no version uses it" beside the hash.

### Edge Cases

- A version without a name: no name part; never an invented label.
- The damaged object is a version record itself (the envelope): the part is "its whole version record".
- The versions cannot be listed (the history itself cannot be read): the message is the old one plus "the versions using it
  could not be listed".
- Many damaged objects: each problem line gets its own words; the cost of finding the versions is one pass over the
  history per report.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every report of a damaged stored object (codes starting `ws.blob.` or `ws.envelope.` whose message names the
  object's hash) on the command line (`validate`, `health`, any command refusal carrying such an error, including the answer of `midigenesis_ws command` and the `album` commands), in the studio
  window (opening a song) and in MCP (the song tools of `midigenesis_ws_mcp --workspace DIR` on its stored song, and that server's refusal to serve it) MUST add, next to the hash, the newest version that uses the object:
  its number (place in history, from 1), id, commit date (`YYYY-MM-DD HH:MM:SS UTC`), every name it was given, and the
  damaged part (its whole version record, or the music, plan, intent constraints or locks it names). In the studio
  window this covers opening a song only (see Assumptions).
- **FR-002**: When more than one version uses the object, the message MUST name the newest (highest number) and the number of versions; when
  none uses it, it MUST say so.
- **FR-003**: Codes, exit values, JSON keys already present and the existing text before the added words MUST stay as they
  are (the words are appended).
- **FR-004**: The added words MUST contain only numbers, ids, dates, the person's version names and fixed part names; never
  stored score or plan content.
- **FR-005**: Finding the versions MUST NOT write, repair or delete anything.

### Key Entities

- **Damage context**: hash, part, versions using it (count), the newest one's number, id, date and name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 3 of 3 places (command line, studio when a song opens, MCP) the planted damage names the version, date, name and part
  (today 0 of 3).
- **SC-002**: With 3 versions sharing the object, 3 of 3 places name the newest and the count 3.
- **SC-003**: 0 codes or exit values change (the planted song's validate still exits 5 with the same code).
- **SC-004**: Each scenario has a test on the person's way that fails when only the hash is printed (planted fault).

## Assumptions

- History-graph damage (MG-4050) is reported by its own lines; this feature adds words to stored-object damage only.
- The studio's own write guard (MG-4049) is separate.
- In the studio window this feature covers opening a song only (the lead's decision, 2026-12-23, after reader W). With a
  damaged older version the window opens the song read-only and names the damage (MG-4049); comparing with that version
  and switching to a branch that uses it still show only the hash. These, and restoring, are MG-4386 (reserved).
