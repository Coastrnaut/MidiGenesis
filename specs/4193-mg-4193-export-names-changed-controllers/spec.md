# Feature Specification: MIDI export never changes a value without saying so

**Feature Branch**: `fix/midi-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: User description: "MG-4193: MIDI export cuts controller values out of range to seven bits without a word (volume 200 becomes 72). AC-1 first shown by a run; AC-2 a value out of range is limited to 0 to 127 and named with track and place, or the export refuses; never another value without a word [planted: the present cut]; AC-3 songs with valid values give the same bytes; AC-4 the same for program, pitch bend and velocity."

## Background (shown by a run, AC-1)

On the gated programs of fb5dd0b012, a project whose guitar track has volume 200, program change 130, pitch bend 9000 and
channel pressure 300 exports with exit 0 and no line, and the file holds volume 72, program 2, bend 8191 and pressure 44
(run notes in research.md). A project file loads such values: only the kind of each control is checked when it is read.
The song check refuses them, so the workspace and the studio never store them; the export command and other readers of
project files do not run that check first.

## Clarifications

### Session 2026-12-22

- Q: Should the export limit a value out of range or refuse the song? → A: Limit and name it (lead decision under the standing rule, reversible): a file from another program still exports, and the song check already refuses such values where songs are stored.
- Q: What does a line look like? → A: `midi_value_limited: track 2 'GTR': controller 7 200 at tick 0 (1.1.0) written as 127`; for a note, `note <id> key <k> velocity 200 at tick T (b.b.t) written as 127`; under the file's `export_report:` header, with `export_drop: value_limited=N` (FR-002, FR-003).
- Q: Does a valid song's export report change? → A: No: no line, no count and the same item count (FR-004).
- Q: How many lines for a file with many limited values? → A: 100, then `midi_value_limited: N more values limited` (FR-005).
- Q: Are note keys out of range in scope? → A: Yes, as the writer's last guard (changed with T016; the first answer was no): a
  project file refuses them on load, so only a song built in memory can bring one (FR-001, Edge Cases).

### Session 2026-12-23

An independent reader found two commands that limited values without a line. Decided unattended with the recommended
defaults (reversible).

- Q: Do `midigenesis pipeline --out` and `midigenesis preview --out` name the values they limit? → A: Yes, with the same
  export report on the error output as the other exports (FR-007).
- Q: How is that shown for `preview`, whose notes come from one engine and stay in range? → A: By the report's other kind: a
  key a MIDI file cannot name (D dorian) gives its line. The report is one text for all kinds, so a limited value would stand
  in it too (FR-007, SC-004).
- Q: Which other places print the report, and how is a new silent one noticed? → A: (lead, 2026-12-23)
  `additive-compare --out`, `recipes compose --out`, `seam-preview --out` and the studio's generator browser (in its message)
  print it too, with the same shared function. A test holds a list of every place that writes MIDI and is red when a new one
  comes without the report (FR-008, SC-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A value out of range is limited and named (Priority: P1)

Someone exports a song whose part has a value outside what a MIDI file can hold. The file gets the nearest value that
fits, and the export says, for each such value, which track, which place, what the value was and what was written.

**Why this priority**: today a loud part (volume 200) becomes a quiet one (72) without a word; the person cannot know.

**Independent Test**: export the planted project and read the export lines and the file.

**Acceptance Scenarios**:

1. **Given** a track 'GTR' with volume (controller 7) 200 at tick 0, **When** it is exported, **Then** the file holds 127
   and one line names track 2 'GTR', controller 7, the place (tick 0, position 1.1.0), the value 200 and the written 127.
2. **Given** program change 130, pitch bend 9000 and channel pressure 300 on the same track, **When** exported, **Then**
   the file holds program 127, bend 8191 and pressure 127, each with its own line.
3. **Given** the planted writer that cuts to seven bits, **When** it writes scenario 1, **Then** it gives 72, and the test
   shows that the real writer differs from it.

---

### User Story 2 - Velocity is limited and named the same way (Priority: P1)

**Why this priority**: AC-4; a note velocity 0 would be a note-off, and 200 is not a MIDI velocity.

**Independent Test**: write a song in memory with note velocities 0 and 200 and a release velocity 300; read the lines.

**Acceptance Scenarios**:

1. **Given** a note with velocity 200, **When** exported, **Then** 127 is written and one line names the note.
2. **Given** a note with velocity 0 or below, **When** exported, **Then** 1 is written and one line names the note.
3. **Given** a release velocity above 127, **When** exported, **Then** 127 is written and one line names the note; a
   release velocity of 0 (not set) is written as 64 as today, without a line.

---

### User Story 3 - Valid songs give the same bytes (Priority: P1)

**Why this priority**: AC-3; every existing export, fixture hash and stored file must stay as it is.

**Independent Test**: export a project with in-range values of every kind and compare the file's SHA-256 with the value
the gated programs of fb5dd0b012 wrote for the same project.

**Acceptance Scenarios**:

1. **Given** the valid twin project (volume 100, program 31, bend 4000, pressure 50), **When** exported, **Then** the
   file's SHA-256 equals the base value and no limit line is printed.

### Edge Cases

- A song with thousands of values out of range: at most 100 lines per file, then one line with the count of the rest.
- A controller number out of range (for example controller 200) is limited the same way and named as the controller number.
- Poly pressure key and value are both limited and named.
- A note key or a track program outside 0 to 127. Every way into the writer read so far checks the range first: the
  project loader (src/core/score.cpp:406), the mutations (src/evolution/mutation_catalog.cpp:57 inRange, used at :117,
  :201, :212), the crossover (src/evolution/crossover_catalog.cpp:157 clamp, :301 song check), the metamorphic transposition
  (src/analysis/metamorphic_relations.cpp:303-309, out of range = not applicable), the loop transposition
  (src/core/loop_region.cpp:71-75), the listening context (src/generators/listen_context.cpp:137-138), the pipeline sequence
  (src/generators/pipeline.cpp:480) and the motif development (src/generators/motif_develop.cpp:204-210). Not read: the chart
  reader, AI answers and the MCP tools beyond the loader. The writer is a library function any caller can reach with a song
  built in memory, so it still limits such a key (on the note-on and the note-off alike, before the same-key check) and the
  program, and names them (`note 7 key 130 at tick 0 (1.1.0) written as 127`), instead of today's seven-bit cut that turns
  key 130 into key 2. Songs from the ways above never meet it, so their files are unchanged.
- Exit codes are unchanged: the export still succeeds; the lines are on the error output with the other export lines.
- The written bytes of a song with an out-of-range value change only where the value was out of range (a planted
  value 200 now gives 127 instead of 72).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each value the MIDI writer puts in a file MUST be limited to its MIDI range: note key, controller number and
  value, program (the track's own and each program change), channel and poly pressure 0 to 127; pitch bend -8192 to 8191; note velocity 1 to 127; release velocity 1 to
  127 (0, not set, is written as 64 as today, without a line; a release velocity below 0 is written as 64 and named as
  not set; above 127 it is written as 127 and named).
- **FR-002**: For each value it limited, the export MUST give one line with the track number and name, the kind (and the
  controller number or the note), the tick and the position (bar.beat.tick, with bar and beat counted from 1 and the tick inside the beat from 0), the
  value of the song and the value written.
- **FR-003**: The lines MUST reach the person on every export that already prints export lines (the export commands, the
  lane export, the studio's export report) and the export's drop report, as one more kind.
- **FR-004**: The bytes of a file whose values are all in range MUST stay as they are.
- **FR-005**: At most 100 lines per file; when there are more, one more line gives the count of the rest.
- **FR-006**: The test MUST reject the planted writer that cuts values to seven bits.
- **FR-007**: `midigenesis pipeline --out` and `midigenesis preview --out` MUST print the same export report on the error
  output as `midigenesis export`: every limited value, rewritten overlap and approximated key; nothing when the file
  changed nothing. Standard output, the exit code and the bytes of the file stay as they are. `additive-compare --out`,
  `recipes compose --out` and `seam-preview --out` MUST do the same for every file they write, and the studio's generator
  browser MUST show the same lines in its message after an export.
- **FR-008**: Every source file that turns a song into MIDI bytes MUST stand in one list with what it tells the person. An
  automatic test MUST fail when a place is not in the list, when a file has more places than its row says, when a place no
  longer gives the report, and when the number of places without a report grows. The places without a report that were found
  on 2026-12-23 are named in the list as open; they are not changed by this feature.

### Key Entities

- **Limited value**: track index and name, kind, controller number or note id and key, tick, position, value of the
  song, value written.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted project, each of the four values out of range gives exactly one line and its limited value
  in the file; the planted seven-bit cut is rejected.
- **SC-002**: The valid twin exports to the same SHA-256 as on the base programs, with no limit line.
- **SC-003**: All existing export tests pass unchanged.
- **SC-004**: `pipeline --project` on the planted project gives the four lines of SC-001 and the count 4, on its valid twin
  none; `preview` in D dorian gives one approximated-key line. With the two print lines taken out (planted) the test fails.
  The same holds for a recipe in A dorian (one line), the eight files of `seam-preview` in D dorian (eight lines) and the
  generator browser in D dorian (its message); `additive-compare` always writes C major and drum notes in range, so its
  print is checked by the list of FR-008 only.
- **SC-005**: The list names 100% of the source files that call the MIDI writer; a planted new file, a planted new call and a
  planted missing report are each found.

## Assumptions

- Limiting (not refusing) is chosen: an export of a song from another program should still give a file, and the song
  check already refuses such values where songs are stored.
- Note keys out of range are limited and named by the writer (FR-001), although a project file refuses them on load and no
  command read so far brings one (Edge Cases).
- Note velocity and key are checked when a project file is read, so a velocity out of range reaches the writer only from a
  song in memory (generators, the program interface); the tests cover it in memory.
- The lines sit in the same export report as agent-spec-2's muted-part note (MG-4195) and beside its lyric events (MG-4123);
  the two lists are separate fields and separate lines, agreed with that agent on 2026-12-22.
- No MGL schema or grammar change; no metric or CHART input changes (the export is not a metric input).
