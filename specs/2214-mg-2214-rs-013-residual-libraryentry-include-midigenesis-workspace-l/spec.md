# Feature Specification: MG-2214 Library facts per location

**Feature Branch**: `feat/r7-g026-workspace`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2214 RS-013 residual: the library entry keeps one versions/branches/interrupted set per identity. When the same workspace identity is found at several locations, the library keeps the versions, branches and interrupted state of each location separately and shows them per location."

## Context

The song library (MG-334) keeps one entry per workspace identity. When the same song is found in two folders (a copy on a
backup drive, a duplicated project folder), the entry is marked "in several places" and lists the paths, but its version
count, branch count and interrupted state come from the newest copy only. The musician cannot tell that the other copy
has fewer versions, another branch or an interrupted session, and so cannot choose which copy to open or keep.

## Clarifications

### Session 2026-12-21

- Q: Which copy's facts does the entry summary keep? → A: The newest copy's, exactly as today (FR-005); per-location records are added beside it, never replacing it.
- Q: Is the last-opened time kept per location? → A: No; it stays per identity (the musician opens the song, the library resolves which copy), so nothing else changes.
- Q: How is a location with a broken per-location record in a file treated? → A: The whole file is refused as damaged (`ws.library.corrupt`), the same rule as every other field; the rebuild replaces it.
- Q: What does the text list show for each location? → A: The existing `copy: <path>` line followed by `  versions N, branches M` and, when interrupted, `, interrupted: <reason>`; entries without per-location records print exactly as before.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each copy's facts are kept and shown (Priority: P1)

The musician rebuilds the library over two folders that both hold the song "Night Drive": one copy has 12 versions on 2
branches, the other 7 versions on 1 branch and an interrupted session. The library list shows both locations, each with
its own versions, branches and interrupted state.

**Why this priority**: it is the ledger acceptance (AC-1).

**Independent Test**: rebuild the library from two sightings of one identity with different facts; the entry holds two
location records with exactly those facts; the list text and the JSON output show both.

**Acceptance Scenarios**:

1. **Given** two sightings of one identity at A (12 versions, 2 branches) and B (7 versions, 1 branch, interrupted
   "agent task left running"), **When** the library is rebuilt, **Then** the entry is "ambiguous" and keeps two location
   records: A with 12 and 2, not interrupted; B with 7 and 1, interrupted with its reason.
2. **Given** that library, **When** it is saved and loaded again, **Then** both location records are unchanged.
3. **Given** that library, **When** the musician lists it, **Then** each location line shows its own versions and
   branches and, for B, the interrupted reason; the JSON output carries the same per location.

---

### User Story 2 - Older library files and single-location entries are unchanged (Priority: P1)

A library file written before this feature (no per-location facts) opens as before, and re-saving it gives the same bytes.
Entries seen at one location are written exactly as before.

**Why this priority**: the workspace rule: optional additions must leave older records and their hashes unchanged.

**Independent Test**: load a library file fixture written by the earlier code (one ok entry, one ambiguous entry, one
missing entry) and save it again; the bytes are identical; a rebuild with single-location sightings writes no new field.

**Acceptance Scenarios**:

1. **Given** an older library file, **When** it is loaded and saved, **Then** the saved bytes equal the original bytes.
2. **Given** an older ambiguous entry without per-location facts, **When** it is listed, **Then** it is shown as before
   (paths only), with nothing invented.
3. **Given** a rebuild where every identity has one location, **When** the library is saved, **Then** no entry carries
   the new field.

### Edge Cases

- The same path sighted twice for one identity: one location record (the newest version wins), as paths are unique.
- An ambiguous entry later sighted at one location only: it becomes "ok" and its per-location records are dropped.
- An entry that goes missing keeps its last known per-location records (like its other last known data) until the
  musician forgets it.
- `resolveWorkspace` choosing a found or moved location clears the ambiguity and the per-location records with it.
- A damaged per-location field in a file is refused like any other damaged field (`ws.library.corrupt`, rebuild keeps a
  copy), never half-read.
- Location records are sorted by path, so the output is deterministic.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For an identity sighted at two or more locations, the library MUST keep one record per location with its
  path, newest version sequence, version count, branch count, last commit time, interrupted flag and interrupted reason.
- **FR-002**: The per-location records MUST survive save and load unchanged.
- **FR-003**: The library list (text and JSON) MUST show each location's facts.
- **FR-004**: Entries with one location, and library files written before this feature, MUST be written and read exactly
  as before (byte-identical on re-save).
- **FR-005**: The entry's existing summary facts (taken from the newest copy) MUST stay as they are, so existing readers
  are unchanged.
- **FR-006**: The library MUST still never choose among several locations and never write into a workspace.

### Key Entities

- **Location facts**: one location of an identity seen in several places: path, head sequence, versions, branches, last
  commit, interrupted, interrupted reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a two-location identity, 2 of 2 locations' facts are kept and shown (0 lost).
- **SC-002**: An older library file re-saves with 0 byte differences.
- **SC-003**: The planted fault (keeping only the newest copy's facts) fails the test.

## Assumptions

- The field is named `locations` in the library file and is written only when non-empty; the schema name stays
  `mg.workspace.library/1` because the addition is optional and older readers ignore unknown keys.
- Location records hold only paths, counts, times and the interrupted reason, the same kind of data the entry already holds; no song content is added (privacy unchanged).
- This extends the MG-334 library (its spec folder and contract are not edited; the addition is described in this folder's contract).
- The studio has no library panel showing counts per entry today; the shown output is the `midigenesis_ws library list`
  text and JSON (the existing library display).
