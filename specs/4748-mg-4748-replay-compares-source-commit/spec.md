# Feature Specification: The replay report compares the source commit

**Feature Branch**: `feat/mg-4748-replay-source-commit`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "MG-4748: the replay report compares the source commit before it says 'this build wrote the record': same, different (names both commits) or unknown when it is missing on either side. It also names the bar and note of the first difference, and an older song that must be upgraded first says how to do that on a copy. No recorded evidence or hash changes."

## Background

`studio reproduce` makes a song again from its stored plan and reports whether the result is the stored music. One line of the
report is about the program: "this build wrote the record". Today that line is given when compiler, floating-point mode, build
type and version number are equal. Two programs made from different source code can agree in all four, so the line can be
false. Every version saved since MG-2609 also stores the source commit of the program that saved it; the report does not read it.

## Clarifications

### Session 2026-12-25

Decided by the builder as reversible defaults; no question was put to the owner.

- Q: Is a version whose four build values are equal but that names no source commit still called the same build? → A: No,
  unknown. Songs saved before MG-2609 keep all other answers of the report.
- Q: Are two equal commits with the dirty mark the same source? → A: Unknown; the commit does not hold the changes.
- Q: Which stored version is compared, when a later version carries the plan forward? → A: The replayed version, because the
  music compared is the one it stores. The build that saved the plan is not compared.
- Q: Does a new entry appear in the report of a plan file? → A: No source commit entry; a first difference only when a
  recording is given and an event differs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The claim about the build is true (Priority: P1)

A researcher replays a song and wants to cite "the same build gave the same notes". The report says so only when the source
commit is known on both sides and equal. Otherwise it names the two commits, or says which side does not name one.

**Why this priority**: The claim is quoted as evidence. A false "same build" makes the evidence wrong.

**Independent Test**: Replay a song whose stored version names, in turn, the commit of the running program, another commit and
no commit, and read the build line of the report.

**Acceptance Scenarios**:

1. **Given** a version saved by a program with the same four build values and the same clean source commit, **When** the song is
   replayed, **Then** the build check is met with the text "this build wrote the record", and the source commit is reported as
   same.
2. **Given** a version with the same four build values and another source commit, **When** the song is replayed, **Then** the
   first line says that the notes are the same and that another build saved the song (when the notes are equal), the build check fails, the report does not say that this build wrote the record, and the reason and the list of build
   differences name both commits.
3. **Given** a version that names no source commit, **When** the song is replayed, **Then** the build check is unknown and the
   reason says that the version does not name it.
4. **Given** a running program that does not know its own source commit, **When** the song is replayed, **Then** the build check
   is unknown and the reason says that this program does not know it.

---

### User Story 2 - The first difference has a place in the music (Priority: P2)

When a replay does not give the recorded music, the person sees where it first parts: the part, the bar, the beat and, when
the difference is a note, the name of the note on each side.

**Why this priority**: Today the report names only the parts whose bytes differ. Finding the place needs another program.

**Independent Test**: Change one note in a recording of a song and replay against it.

**Acceptance Scenarios**:

1. **Given** a recording in which one note of one part was changed, **When** the plan is replayed against it, **Then** the report
   names that part, the bar and beat of the note, and the note on both sides.
2. **Given** a recording equal to the replay, **When** the plan is replayed against it, **Then** the report names no first
   difference.

---

### User Story 3 - An older song says what to do (Priority: P3)

A song folder stored by an older MidiGenesis has to be upgraded before the report can read it. The report never upgrades it by
itself. The refusal now says how to do it without changing the original: copy the folder, run `midigenesis_ws backup` on the
copy, then replay the copy.

**Why this priority**: The refusal today is a dead end, but it affects old songs only and loses nothing.

**Independent Test**: Replay a song folder in the previous storage format, follow the words on a copy, and replay the copy.

**Acceptance Scenarios**:

1. **Given** a song folder in an older storage format, **When** it is replayed, **Then** the report is refused as today, with the
   steps in the message, and no file of the folder changes.
2. **Given** a copy of that folder on which the named command was run, **When** the copy is replayed, **Then** the report is
   given.

### Edge Cases

- A commit that ends in `-dirty` stands for source code with changes that the commit does not hold. Two equal commits of which
  at least one is dirty are unknown, never same. Two different commits are different, dirty or not.
- When one of the four older build values differs, the result stays different; when one of them is not recorded, it stays
  unknown. An equal source commit never turns these into same.
- A version whose stored build data is damaged counts as a version that does not name its commit.
- A plan file without a song has no record: its build answer stays unknown with the reason of today, and its report has no
  source commit entry.
- When only a hash of the recording is given there is no recorded music to compare, so no first difference is named.
- When the two files hold the same events and differ only in how the bytes are written, no first difference is named; the parts
  whose bytes differ are listed as today.
- One side ends earlier: the side without an event is left out, and the place is that of the other side's event.
- The two files count time in different units: the units are named and no bar, because the events cannot be compared one by one.
- The first difference is not a note (a tempo, a controller, a name): the bar and the event are named, no note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST compare the source commit that the replayed version stores with that of the running program, and
  give one of three results: same, different, unknown.
- **FR-002**: The result MUST be same only when both commits are known, equal and without the dirty mark; different when both
  are known and name different commits; unknown in every other case.
- **FR-003**: The report MUST say "this build wrote the record", and call the build the same, only when the four build values
  are equal and the source commit is same.
- **FR-004**: When the commits differ, the reason of the build check and the list of build differences MUST name both commits.
- **FR-011**: When the notes are equal and the build is the only failed check, the first line that a person reads MUST be "The notes
  are the same; the song was saved by another build". The values of the report stay as they are.
- **FR-005**: When the commit is unknown, the reason MUST say which side does not name it, or that the commit is equal and a
  build had changes that it does not hold.
- **FR-006**: The report of a song MUST give the result, both commits and the reason as an entry of its own.
- **FR-007**: When there is recorded music and one of its events differs from the replay, the report MUST name the first
  difference: the part, its bar and beat (counted from 1) and the event on each side, with the note's name when it is a note.
  First means the first event of the first part that differs, in the order of the file.
- **FR-008**: A refusal because the song needs an upgrade MUST keep its code and say how to upgrade a copy; it MUST name no path
  and change no file.
- **FR-009**: The feature MUST NOT change recorded evidence, stored songs, the notes a plan gives, or any hash. The report of a
  plan file without a recording MUST stay byte for byte as it is.
- **FR-010**: Every other entry of the report MUST keep its name. Its meaning MUST stay too, except that the build answer now
  also needs an equal source commit.

### Key Entities

- **Recorded build**: What a stored version says about the program that saved it: four build values and, since MG-2609, the
  source commit.
- **First difference**: The place where a replay parts from the recording: part, bar, beat and the event on each side.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted cases (equal clean commit, other commit, none in the version, none in the program, equal dirty
  commit) 5 of 5 results are right, and "this build wrote the record" appears in the first only.
- **SC-002**: For a recording with one changed note, the report names the right part, bar, beat and both notes.
- **SC-003**: A person with a song in the previous format gets its report by following the refusal's own words on a copy, and
  every file of the original keeps its bytes.
- **SC-004**: No file under recorded evidence changes, and the existing replay checks give the same outcomes and hashes.

## Assumptions

- A commit result that is not same makes the replay "limited" (unknown) or "invalid" (different), as the other build values do
  today. A song saved by yesterday's build is therefore no longer called a fair replay by today's, even when the notes are
  equal; the answer about the notes stays separate.
- A program knows its commit from the time its build was configured. Changes made later without configuring again are not seen;
  this is a known limit of that label and is not changed here.
- The upgrade itself (safety copy, order of steps) is today's and stays as it is; the feature only describes it.
- The wording is a default for the owner. No consent or privacy text is touched.
- Out of scope: the MCP replay tool, the replay of a whole history (it already lists the commits), and the window.
