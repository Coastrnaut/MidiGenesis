# Feature Specification: Offline song indexes in the results repository

**Feature Branch**: `chore/mg-3456-song-index`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3456 (research ask LD-06, RP-708, `offline-song-index.md` on `research/paper`): one small step writes
`songs/index.csv` (path, sha256, bytes, sorted by path) for every `.mid` of 12 offline entries of the private results
repository, so the keep-every-MIDI rule can be checked there. No song is moved, renamed or rewritten.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: The closing records also name E01, E07 and E29 as missing an index; are they in scope? → A: No. Their folders in the
  results repository hold no `.mid`, so there is nothing to index; only the 12 listed entries are.
- Q: What about the partial E02 index (345 of 600 songs)? → A: It is never overwritten. The songs stored beside it are
  indexed into the staging folder and compared with it, and the differences are reported.
- Q: Where may the output go? → A: The person names the output folder each time; there is no default.
- Q: What happens when a target index exists? → A: Same bytes: unchanged. Other bytes: refuse (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write the missing indexes (Priority: P1)

The keeper of the results repository runs one command and gets one index per listed offline entry.

**Why this priority**: 33,325 kept songs have no index, so nobody can check that they are complete and unchanged.

**Independent Test**: run the command on a small made-up tree and on the 12 real entries, with the output in a staging
folder.

**Acceptance Scenarios**:

1. **Given** an entry folder with `.mid` files at several depths, **When** the index is written, **Then** it has one
   header row and exactly one row per `.mid`, sorted by path, with the file's sha256 and byte size.
2. **Given** indexes written by a first run, **When** the command runs again, **Then** the files are byte-identical.
3. **Given** a folder or file whose name contains "holdout" in any letter case, **When** the index is written, **Then** it is not entered,
   opened, hashed or listed.
4. **Given** an index already at the target path with different content, **When** the command runs, **Then** it refuses, names
   the file and leaves it unchanged.

### User Story 2 - Check an index later (Priority: P2)

A reader checks at any time that an entry still has exactly its indexed songs with the same bytes.

**Why this priority**: an index is only useful when it can be compared with the files.

**Independent Test**: check a good index, then plant a changed, a missing and an unlisted song.

**Acceptance Scenarios**:

1. **Given** a correct index, **When** it is checked, **Then** the result is a pass with the number of rows.
2. **Given** a changed, missing or unlisted `.mid`, **When** the index is checked, **Then** the check fails, names the
   entry and gives the first row that differs.

### Edge Cases

- A listed entry folder is missing, or holds no `.mid`: the run fails and names it; no empty index is written.
- A path holds a character that would break a plain comma-separated row or the file walk (comma, double quote,
  semicolon, square bracket, backslash or line break): the run fails and names it instead of writing a wrong row.
- A run stops half way: entries already finished keep their complete index, and the next run reports them as unchanged. An
  index cut off in the middle of writing has other content, so the next run refuses it (FR-005); the person deletes that
  one staged file and runs again.
- The extension is written `.MID`: the file counts as a song.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One command MUST write `<output folder>/<entry>/songs/index.csv` for each entry, by default the 12 entries
  E10-r2, E15-r3, E15-r4, E17-r2, E39-r2, E41-r2, E44-r2-analysis, E51-r2, E52-r2, E59-r2, E64-r2 and E65-r2.
- **FR-002**: An index MUST start with the header `path,sha256,bytes`, followed by one row per `.mid` anywhere under the
  entry: path relative to the entry with forward slashes, lowercase sha256, size in bytes. Rows are sorted by path in
  byte order and lines end with a single line feed.
- **FR-003**: Any file or folder whose name contains "holdout" (any letter case) MUST be left out before it is entered or opened.
- **FR-004**: The command MUST NOT change, move or delete any source file, and MUST write only index files under the output
  folder the person names.
- **FR-005**: An existing index with other content MUST never be overwritten; identical content counts as unchanged.
- **FR-006**: The command MUST print the row count per entry and the total, as found. It holds no expected count.
- **FR-007**: A check mode MUST rehash every file and fail on any changed, missing or unlisted song, writing nothing.
- **FR-008**: A missing entry folder, an entry without songs, or an unsafe path (see Edge Cases) MUST stop the run with a message
  naming it.

### Key Entities

- **Offline entry**: one experiment folder under `rc1/offline` of the results repository.
- **Song index**: `songs/index.csv` directly under an entry.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 12 index files with 33,325 rows in total, headers not counted. A different real count is reported with its
  evidence, never adjusted.
- **SC-002**: A second run gives 12 byte-identical files.
- **SC-003**: Every `.mid` of the 12 entries has exactly one row, and every hash matches one computed by a second,
  independent tool.
- **SC-004**: The results repository shows no change caused by the work; the lead commits the staged files.

## Assumptions

- Copying the staged files into the results repository and committing them is the lead's step, outside quiet windows.
- "Every `.mid`" means every one outside "holdout" names; those are neither counted nor reported by name.
- Only songs stored in the results repository can be indexed. Moving songs, and the index files of other lanes, are out
  of scope.

## Dependencies

None. No provider call, network access or native build.
