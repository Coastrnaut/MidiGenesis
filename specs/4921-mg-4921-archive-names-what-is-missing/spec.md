# Feature Specification: An archive never says it is complete while something is left out

**Feature Branch**: `feat/mg-4921-archive-names-what-is-missing`

**Created**: 2026-12-25

**Status**: Draft

**Input**: With more than 64 branches the readable copies of `main` are missing from a portable archive, yet the export says "exported the whole song".
Find every limit of the archive export and import and every place that says "complete", "all" or nothing. Nothing is left out without a word.

## Background

A portable archive holds the whole song as a database, which restores every version, and beside it **readable copies**: for the newest version of each
branch a MIDI file and a list of its notes, for a person who does not have this program. Four things go wrong today:

1. At most 64 versions get readable copies, the newest branches first. The oldest branch is dropped first, and that is `main`. No message says so.
2. The check of an archive says "the archive is the whole song" when readable copies are missing.
3. A readable copy above 16 MiB, an asset above 1 GiB or a database above 4 GiB - 1 byte is written and reported as checked. The same program then refuses to
   check or to import that archive.
4. The studio's message does not name the AI drafts that are left out, and `studio export --format archive` names nothing that is left out.

## Clarifications

### Session 2026-12-25

Decided by the build agent with the recommended option (reversible); the lead is told.

- Q: Is the number of 64 versions with readable copies raised? → A: No. An archive may hold 256 entries, so a higher number only moves the limit. `main` comes first
  and the rest is named.
- Q: Does a readable copy above 16 MiB stop the export? → A: No. The song is whole without it, so the copy is left out and named. Only what a restore needs (the database, an
  asset) stops the export.
- Q: Which exit code do the export and the check give when readable copies are missing? → A: 0. No music is lost; the text and the JSON answer name the branches.
- Q: What does the first line of the check say then? → A: `the archive holds the whole song, but 6 branches can only be read with this program: 'a', 'b', ...`. The sentence
  "the archive is the whole song" stays for archives where every branch has its readable copy.
- Q: How does the export know that the import accepts the archive? → A: It runs the import's own checks on the written file before that gets its name. One set of rules
  then holds for both, also for rules that are added later.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The main version is readable, and the rest is named (Priority: P1)

A person with a song of many branches exports a portable archive to give it away or to keep it for years.

**Why this priority**: the readable copy of `main` is what somebody without the program needs most, and it is the first that is dropped.

**Independent Test**: export a song with 70 branches that all have their own newest version; open the archive's list of readable copies; read the messages.

**Acceptance Scenarios**:

1. **Given** a song with 70 branches, **When** it is exported, **Then** the readable copies of `main` are in the archive, and the export names the branches that have
   none and says that a restore still returns them.
2. **Given** the same archive, **When** it is checked, **Then** the check names the same branches and does not say that the archive is the whole song without that exception.
3. **Given** the same archive, **When** it is restored or imported, **Then** every branch and every version is there.
4. **Given** a song with 64 branches or fewer, **When** it is exported, **Then** the archive holds a readable copy for every branch and no such line appears.

### User Story 2 - An archive that was called checked can be opened (Priority: P1)

A person exports a song whose parts reach a limit of the import.

**Why this priority**: the person deletes or gives away the original because the program said that the archive was checked.

**Independent Test**: lower each limit for the test, export a song that exceeds it, and compare the folder before and after.

**Acceptance Scenarios**:

1. **Given** a database or an asset larger than the import accepts, **When** the song is exported, **Then** the export refuses, names the part, its size and the limit, no
   archive gets the name, an archive that had the name is unchanged, and so is the song.
2. **Given** a readable copy larger than the check accepts, **When** the song is exported, **Then** the archive is made without that readable copy, the export names the branch,
   and the check of the archive passes and names it too.

### User Story 3 - Every route says the same (Priority: P2)

A person exports from the studio window, with `midigenesis_ws export` or with `studio export --format archive`.

**Why this priority**: what is left out does not depend on the route, so neither may the message.

**Independent Test**: export the same song on the three routes and compare what each says is left out.

**Acceptance Scenarios**:

1. **Given** any song, **When** it is exported on any of the three routes, **Then** the answer names the stored AI transcripts, the records of AI exchanges and the AI drafts that
   were refused or not accepted as left out.
2. **Given** a song with more than 64 branches, **When** it is exported on any of the three routes, **Then** the answer names the branches without readable copies.

### Edge Cases

- Two branches have the same newest version: one readable copy serves both, and neither is named as missing.
- Two branches that are not `main` were made at the same moment: the order stays the one of today.
- More than 10 branches are without readable copies: 10 names and the number of the others; the JSON answer has all names.
- A branch has no version yet: it has nothing to copy and is not named.
- An archive of an earlier version lacks the readable copies of `main`: the check names `main`.
- An archive was made without any readable copies: the check says so in one sentence instead of naming every branch.
- An asset grows while the export runs: the size that was read into the archive counts.
- The list of notes of a very large song is too large even for the program to read back, which stopped the export until now: the copy is left out and named like any other above 16 MiB.
- A copy that is left out for its size takes no place among the 64.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When not every branch can get a readable copy, `main` MUST get one first; the others follow newest first, as before.
- **FR-002**: The export MUST report every branch whose newest version has no readable copy, with the reason: more than 64 versions, or a copy larger than 16 MiB.
- **FR-003**: `midigenesis_ws export`, `studio export --format archive` and the studio MUST name these branches, in text at most 10 names and the number of the others, in
  JSON all of them, and MUST say that a restore returns them.
- **FR-004**: `midigenesis_ws check-archive` MUST name the same branches for an archive of any age that it can check and MUST NOT say "the archive is the whole song" then.
  Its first line says that the archive holds the whole song and which branches can only be read with this program. The exit code stays 0: no music is lost.
  One kind of archive is still refused as before: one that an earlier version wrote with a readable copy above 16 MiB (see Assumptions).
- **FR-005**: The three export routes MUST name the stored AI transcripts, the records of AI exchanges and the AI drafts that were refused or not accepted.
- **FR-006**: The export MUST refuse an archive that the import of this program refuses for any reason (size, number of entries, name, compression), before the archive gets its name, and
  MUST name the part, its size and the limit. An archive with that name and the song MUST stay unchanged, and no temporary file may remain.
- **FR-007**: A readable copy larger than the check accepts MUST be left out together with its other file, and be named as in FR-002.
- **FR-008**: The export MUST apply the import's own checks to the written archive, and the limits MUST have one definition for export, import and check.
- **FR-009**: An archive of a song with 64 distinct newest versions or fewer and nothing above a limit MUST have the same files with the same bytes as before.

### Key Entities

- **Readable copy**: the MIDI file and the list of notes of one version, inside the archive.
- **Left out**: something the song holds and the archive does not, named with its reason.
- **Limit**: a size or number above which the import or the check refuses an archive.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a song with 70 branches (`main` and 69 others), `main` has a readable copy and all 6 branches without one are named on each of the three export routes and by the check.
- **SC-002**: 100% of the archives that an export reports as made pass the check and the import of the same program, also at each limit and one byte above it.
- **SC-003**: After each refused export the song and an earlier archive have the same bytes, and the folder holds no new file.
- **SC-004**: All archive tests from before pass; only expected texts and the choice of branches above 64 change, and each change is listed.
- **SC-005**: With the code of today planted, the tests of this feature fail.

## Assumptions

- The number 64 stays: an archive may hold 256 entries, and 64 readable copies with 64 assets use 196 of them.
- A missing readable copy is no damage. The database holds every version, so the export succeeds.
- MG-4922 (an archive of a very large song) keeps its own id for what FR-007 does not solve, such as a song whose stored version is itself too large to read. MG-4923 (a silent cut in other
  commands) is separate.
- An archive that an earlier version wrote with a readable copy above 16 MiB is still refused by the check, and still imported. The check does not call it complete.
- Local backups have no readable copies; their message is not changed.
