# Feature Specification: Small messages that report less than happened (MG-4264)

**Feature Branch**: `fix/mg-4262-4264-album-truth`

**Created**: 2026-12-23

**Status**: Draft

**Input**: Ledger row MG-4264. Five commands succeed and are silent about something the person asked for or gave and did not get: tracks of a MIDI
file that were not read, a part that a section should have and does not, words of a request that had no effect, a plan file without the new fill,
and a part of a score without music.

## Clarifications

### Session 2026-12-23

No person was asked. Each answer is the careful and reversible default.

- Q: Does one of these commands now fail? → A: No. The message is added, the exit code and the result stay (FR-008).
- Q: How is a left-out track named that has no name of its own? → A: By its number in the file, counted from 1 (FR-001).
- Q: Is a part that is silent because its section does not carry the source named too? → A: Yes. The person listed it, and the section is silent
  without a word today (FR-003).
- Q: Does the program write the fill into the plan file from now on? → A: No. The plan language has no place for single notes of an engine part;
  one sentence says it (FR-005).
- Q: Are unused words listed when a model made the plan? → A: No. The rule only knows what the built-in planner reads (FR-004).
- Q: May a message hold something about the person or the computer? → A: No, only names and words from the person's own file or request (FR-010).
- Q: Is a part of a score that is in the file but has no bar named too? → A: Yes, like a part that is not there: nothing of it could be read (FR-006).
- Q: Can a fill change no note, and can an engine write none without a fault? → A: Both. A bass whose range holds no note of the key stays silent, and
  an engine that only plays before every fourth bar line has nothing in a section of three bars (edge cases).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every track that was left out is named (Priority: P1)

A MIDI file says in its header that it has three tracks, but it holds four. The program reads three. A person who turns the file into a chart, or
adds it to an album, wants to know which track is missing.

**Why this priority**: music is lost, and nothing says so.

**Independent Test**: make such a file with a named and an unnamed fourth track, run both commands, read the replies.

**Acceptance Scenarios**:

1. **Given** a file whose fourth track "KEYS" is not counted in the header, **When** it is turned into a chart, **Then** the report has a loss that
   names "KEYS" and its number in the file, and a warning says the same.
2. **Given** the same file, **When** it is added to an album as a song, **Then** the reply has a warning that names "KEYS".
3. **Given** a file with two such tracks of which one has no name, **When** the same commands are used, **Then** both are named, the second by its
   number.
4. **Given** a file whose header is right, **When** the same commands are used, **Then** the replies are byte for byte the ones of before.

---

### User Story 2 - A part that a section should have and does not is named (Priority: P1)

A person builds a song from an eight-bar source and a list of sections with their parts. A section lists strings, but neither the source nor the
style has strings. Or a section lists the source's drums but does not carry the source. The section is then poorer than planned, or silent.

**Why this priority**: a whole section can be silent with a success message.

**Independent Test**: build a song from two such plans and read the reply.

**Acceptance Scenarios**:

1. **Given** a section that lists a part which neither the source nor the style has, **When** the song is built, **Then** a note with the code
   `arrangement.role_missing` names the section and the part and says why.
2. **Given** a section that lists parts of the source but does not carry the source, **When** the song is built, **Then** each silent part is named
   with that section.
3. **Given** a plan in which every listed part sounds, **When** the song is built, **Then** the reply is byte for byte the one of before.

---

### User Story 3 - Words of a request without effect are named (Priority: P2)

A person asks `studio song create` for "a funk song with tuba, violin and drums". The song has neither tuba nor violin. The two other commands that
make a song from words already list such words.

**Why this priority**: the song is there and good; only the wish was not heard.

**Independent Test**: run the command with that request and read the reply.

**Acceptance Scenarios**:

1. **Given** a request with "tuba" and "violin", **When** the song is made offline, **Then** the reply lists both words and a warning says that
   they had no effect.
2. **Given** a request in which every word is used, **When** the song is made, **Then** the reply is byte for byte the one of before.
3. **Given** a request that a model plans, **When** the song is made, **Then** no such list is given, because the model has read every word.

---

### User Story 4 - The plan file of a fill says that it holds no fill (Priority: P2)

A person adds a fill with `midigenesis mgl fill` and lets it write the plan and the project. The plan file is the old plan; the fill is only in the
project. Whoever compiles the plan later loses the fill.

**Why this priority**: the loss comes later and is hard to trace.

**Independent Test**: run the command, compare the two plan files, read the reply and the help.

**Acceptance Scenarios**:

1. **Given** a plan and its project, **When** a fill is written to both output files, **Then** the reply says in one sentence that the plan file does
   not hold the fill and that the project does, and the help of the command says it too.
2. **Given** a dry run, **When** no file is written, **Then** the reply is byte for byte the one of before.

---

### User Story 5 - A part of a score without music is named (Priority: P3)

A score file lists three parts and holds the music of two. The person reads, exports or checks it.

**Why this priority**: such a file breaks the rules of its format, so it is rare.

**Independent Test**: take a good score, remove the music of one part, and check it.

**Acceptance Scenarios**:

1. **Given** a score whose list names the part "BASS" without music for it, **When** it is checked, **Then** "BASS" is listed under what was not read.
2. **Given** the same score, **When** another command reads it, **Then** the message about what was not read names "BASS".
3. **Given** a complete score, **When** the same commands are used, **Then** the replies are byte for byte the ones of before.

### Edge Cases

- The left-out track is damaged or cut off: it is still counted, and named by its number when its name cannot be read.
- A track name has letters that are not readable text: it is shown in the same readable form as other track names.
- A file has hundreds of left-out tracks: 256 are named, and the number of the others is given.
- A role is listed twice in a section: it is named once.
- A role sounds in a section only through the fill before the next one: it counts as sounding.
- An engine of the style writes no note in a section, because the section is too short for it: the part is named, with that reason.
- A request file made from targets has no words of the person: no list is given.
- A fill that changes no note: no sentence, because the plan file misses nothing.
- A score lists a part twice: it is named once. The listed part has no name: it is named by its identifier.
- A part of a score is there but has no bar at all: it is named.
- A part of a score is there and holds only rests: it is not named, because its music, silence, was read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a MIDI file holds more tracks than its header counts, turning it into a chart MUST list the loss with the number of tracks left out
  and, for each of the first 256, its name and its number in the file, in the report and as a warning.
- **FR-002**: Adding such a file to an album as a song MUST warn with the same names. Where the program already tells about such tracks without their
  names, the names MUST be added.
- **FR-003**: Building a song from a source MUST name every part that a section lists and that has no note there, with the code
  `arrangement.role_missing`, the section, the part and the reason.
- **FR-004**: `studio song create` MUST list the words of the request that had no effect, when the built-in planner made the plan (a word has no effect when the planner reads the same
  request without it; common words such as `a`, `song` or `with` and words that the planner understands when they stand alone and the
  words of the style name that the program matched in the request are not listed, and each word is listed once). It uses the same rule as the two commands that already do this.
- **FR-005**: `mgl fill` MUST say, when it wrote a plan file that does not hold the fill, that this is so and where the fill is. Its help says it too.
- **FR-006**: Reading a score MUST list every part that the score names and that has no music (it is not in the file, or it has no bar), as something
  that was not read.
- **FR-007**: Without such a case, every reply MUST be byte for byte the one of before: new fields and lines are absent.
- **FR-008**: What the commands make (songs, charts, plans, projects) and their exit codes MUST NOT change.
- **FR-009**: The command pages MUST name each of the five messages: `docs/cli/README.md`, and `docs/mgl/README.md` for `mgl fill`.
- **FR-010**: No message holds anything but names and words from the person's own file or request, beside the program's own fixed words and numbers:
  no place on the computer and nothing about the person.

### Key Entities

- **Track left out**: name (may be empty), number in the file.
- **Silent listed part**: section, part, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In each tested case, 100% of the missing tracks, parts and words are named in the reply; of more than 256 tracks the first 256 are
  named and the number of the others is given.
- **SC-002**: For each of the five messages there is a test that runs the command as a person does and fails on the program of before.
- **SC-003**: The replies of the good cases in the tests differ from those of before in nothing that this feature adds; the files they write are
  equal byte for byte.

## Assumptions

- Success stays success: the commands did what they can, and the exit code does not change.
- Not in this feature: the read-back of what `studio song create` understood, with values and sources (MG-3857). A word that the built-in planner reads as a
  part (for example `strings`), but that the style of the song does not play, is not listed; that belongs to that read-back.
- Not in this feature: the warnings of a compiled text that `studio album add-track --song` passes on (MG-4262). This feature adds only the tracks
  left out of a MIDI file.
- Not in this feature: the other findings about an arrangement (`arrangement.truncated` and so on), which the program makes sure of itself.
- Research measured the five cases (report false-success.md, branch research/paper).
