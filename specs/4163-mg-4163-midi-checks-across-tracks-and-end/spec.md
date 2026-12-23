# Feature Specification: MG-4163 The MIDI checks see overlaps across tracks, notes past the end and tempo changes inside a bar

**Feature Branch**: `fix/midi-faults`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "Four of twelve planted files pass the MIDI checks without a word: the same pitch overlapping in two tracks on one channel, a note that rings past the requested end, one file track on two channels split into two parts, a tempo change inside a bar. AC-1 overlaps are remembered per channel across tracks and named with both tracks [planted: memory per track]; AC-2 a note past the requested end gives form.extra_bars with a stated ring-out tolerance [planted: start only]; AC-3 one line says that a track was split by channel (with MG-1606); AC-4 a tempo change inside a bar is a note, not a warning; AC-5 the ten checks that work stay as they are, no value the CHART reads changes, warnings on committed plans are listed before and after."

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Should overlaps on the percussion channel (channel 10) be reported across tracks? → A: No. General MIDI drum sounds ignore note-off, so the overlap changes nothing heard; channel 10 is left out (Edge Cases, FR-001).
- Q: How long may a last note ring past the requested end before form.extra_bars names it? → A: One bar: the length of the bar after the requested end (FR-003). A note that ends at or before that bar line passes.
- Q: When a note overlaps notes of several other tracks, which track does the warning name? → A: One warning per note, naming the note's own track and the first other track in song order whose note still sounds.
- Q: Does a format 0 file get the split line? → A: No. A format 0 file has one track by definition, and reading it per channel is the documented way (MG-1606 AC-1); the line is for format 1 and 2 files only (FR-004).
- Q: How are the warnings on committed plans listed before and after (SC-004)? → A: Every committed plan under tests/fixtures (`*.mgl`) is compiled to MIDI with `midigenesis mgl compile` and checked with `midigenesis validate`, once by the base programs of fb5dd0b012 and once by this branch's build; both lists go to checks/committed-plans.md in this folder. The base list can be made now; the second waits for the combined build.

## Background

Research (RP-221, RP-729, 2026-12-22) planted twelve faulty MIDI files; four passed without a word on 37b6567bed. Re-read on fb5dd0b012 (the base of this branch), none is cured:

1. src/core/validate.cpp:99 starts the memory of when each key was last released anew for every track, so two tracks on one channel that hold the same key at once are never reported. In a MIDI file the first note-off on that channel and key ends both.
2. src/analysis/findings.cpp:380-385 gives form.extra_bars only for a note that starts at or after the requested end; a note that starts in time and rings for bars after it is not named.
3. src/midi/smf.cpp:956-972 makes one part per channel of a file track; when one track of a format 1 file uses two channels, two parts appear ("name ch1", "name ch2") with no line that says so.
4. src/midi/smf.cpp:712-726 keeps every tempo change at its tick; a change inside a bar is kept but not mentioned.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two tracks that hold one key on one channel are named (Priority: P1)

A person checks a song (`midigenesis validate`) in which two tracks share a MIDI channel and both hold the same key at once. They see one warning per such note naming both tracks, because in a MIDI file the first note-off ends both notes.

**Why this priority**: the file sounds different from the song (a note is cut short) and nothing says so today.

**Independent Test**: a two-track format 1 file on one channel with overlapping C4 notes, checked by the command; and the same song in memory.

**Acceptance Scenarios**:

1. **Given** tracks A and B on channel 1, A holds C4 from beat 1 to beat 4 and B strikes C4 at beat 2, **When** the song is checked, **Then** one warning names the key, the channel and both tracks.
2. **Given** the same notes on two channels, **When** checked, **Then** no such warning.
3. **Given** the planted check that remembers notes per track only, **When** it reads the song of scenario 1, **Then** it finds nothing, and the test shows that the real check differs from it.

---

### User Story 2 - A note that rings past the requested end is named (Priority: P1)

A person checks a song against a brief with a length (`midigenesis adherence --findings`). A note that starts in time but rings more than one bar past the requested end gives form.extra_bars at that note. A last note or chord that rings out for up to one bar is a natural ring-out and passes.

**Why this priority**: the song is longer than asked and the check says nothing.

**Independent Test**: a 4-bar brief and songs whose last note ends inside bar 5 (passes) and in bar 7 (named).

**Acceptance Scenarios**:

1. **Given** a brief of 4 bars and a note from bar 4 that ends in bar 7, **When** checked, **Then** form.extra_bars names that note.
2. **Given** a note from bar 4 that ends inside bar 5, **When** checked, **Then** no form.extra_bars.
3. **Given** a note that starts after the requested end, **When** checked, **Then** form.extra_bars is as today (that note, today's text).
4. **Given** the planted check that looks at starts only, **When** it reads scenario 1, **Then** it finds nothing.

---

### User Story 3 - The import says what it did with a track on two channels and with a tempo change inside a bar (Priority: P2)

A person opens a format 1 MIDI file whose one track plays on two channels, or whose tempo changes inside a bar. The import tells them in one note line each: which file track was split into which parts, and where the tempo changes inside a bar. Both are notes, not warnings: nothing was lost.

**Why this priority**: the parts the person sees differ from the file's tracks, and a tempo change off the bar line may surprise a plan written per bar.

**Independent Test**: planted files opened by `midigenesis validate`; the note lines are read.

**Acceptance Scenarios**:

1. **Given** a format 1 file whose track 2 "Keys" plays on channels 1 and 2, **When** opened, **Then** one note line says that track 2 "Keys" was split by channel into "Keys ch1" and "Keys ch2".
2. **Given** a tempo change at beat 3 of bar 2, **When** opened, **Then** one note line names the bar, the beat and the tempo, and no warning line is printed for it.
3. **Given** a format 0 file (one track, several channels), **When** opened, **Then** no split line: splitting by channel is how a format 0 file is read.
4. **Given** a file with a ritardando (40 tempo changes, none on a bar line) and real losses (a third track the header does not name, two bytes after a track's end mark, a release velocity not kept), **When** `midigenesis validate` or `midigenesis analyze` opens it, or the Studio imports it, **Then** the losses come first and keep their warning labels (`warning [code]` in validate, `lost:` in analyze, `Lost:` in the Studio), the tempo changes are one note line with their number and the first place, the Studio's "import warnings" count leaves the notes out, and the full list of 40 lines stays in the import report (JSON and the program interface).
5. **Given** the planted readers that show every report line in its order (core), that print every open line as a note (core), and the Studio message as it was built on fb5dd0b012 (Studio test), **When** they read scenario 4, **Then** each gives 40 tempo lines or a loss after a note or a loss called a note, and the tests show that the real readers differ.

### Edge Cases

- Overlaps on the percussion channel (channel 10) are not reported across tracks: General MIDI drum sounds ignore note-off.
- Muted tracks do not sound and are left out of the overlap memory.
- An overlap inside one track keeps today's check (score.overlap) and is not reported twice.
- Two MIDI ports: the same channel number on two ports is two instruments, and the first note-off ends only the note on its own port. A part is on the port it came from while it keeps the channel it came from (the route the export replays, MG-3582); every other part is on the first port. Overlaps are looked for per channel of one port; on a port other than the first, the warning names it ("on channel 1 of port 2").
- A tempo change at a bar line gives no note; a tempo change at tick 0 gives none.
- A file track with notes on one channel and only controllers on another is split today too; the line names every part made.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song check MUST remember, per MIDI channel of one port (other than channel 10; ports as in Edge Cases), the notes of every sounding track, and MUST give one warning `score.overlap_across_tracks` for each note that starts while a note of the same key from another track on that channel still sounds, naming the key, the channel (and the port when it is not the first), the note's own track and the first other track in song order whose note still sounds.
- **FR-002**: That warning MUST be a warning whatever the overlap policy, so that no song that passes today fails.
- **FR-003**: The brief check MUST give form.extra_bars for a note that ends more than one bar (the length of the bar after the requested end) after the requested end, located at the note that ends last (on a tie: the lower track in song order, then the lower note id), with the severity of today's form.extra_bars (hard); when a note starts at or after the requested end, the finding is today's. The adherence command's exit code does not change (violations are reported in its JSON).
- **FR-004**: Opening a format 1 or 2 file MUST add one note line `import.track_split_by_channel` for each file track whose events became more than one part, naming the file track and the parts.
- **FR-005**: Opening a file MUST add to the import report one line `import.tempo_inside_bar` for each tempo change that is not on a bar line (tick 0 and bar lines excluded), naming the bar, the beat, the tick and the tempo; the report keeps every line. The readers for people (`midigenesis validate`, the error output of `midigenesis analyze` and the other commands that open a MIDI file for analysis, the Studio's import message) MUST show: first the losses (`import.tracks_left_out`, `import.bytes_left_out`, `import.release_velocity`) in report order, then the other lines in report order; when the report has more than one `import.tempo_inside_bar` line, one line at the place of the first, "N tempo changes are inside a bar and kept at their ticks; the first: <the first line's text without its ending " is inside a bar; it is kept at its tick">"; a single tempo line keeps its own text. `midigenesis validate` MUST print only `import.track_split_by_channel` and `import.tempo_inside_bar` as `note [code]`; every other line keeps `warning [code]` (or the MG-879 warning text) as on fb5dd0b012.
- **FR-006**: The song read from a file, its notes, tempos and metrics MUST stay as they are; only report lines are added. The three loss codes are never called a note: `warning [code]` in validate, `lost:` in analyze, `Lost:` in the Studio. The number before "import warnings" in the Studio's message counts the lines that are not open notes plus the three losses; other open notes (bass named, sections and chords estimated, defaults assumed, the two MG-4163 notes) are not counted.
- **FR-007**: Each test MUST reject its planted fault: the per-track memory (FR-001), the start-only check (FR-003), the readers that keep report order and every tempo line (PF-5, FR-005), that call every open line a note (PF-6, FR-005 and FR-006), and the Studio message of fb5dd0b012 (PF-7, FR-006).

### Key Entities

- **Report line**: a warning or note of the song check, the brief check or the import, with a code, a message and a place.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the four planted cases gives exactly one named line; each of their clean twins gives none.
- **SC-002**: Every planted fault of FR-007 is rejected by its test.
- **SC-003**: All existing tests of the song check, the brief check and the import pass unchanged.
- **SC-004**: checks/committed-plans.md lists, for every `*.mgl` under tests/fixtures, the lines of `midigenesis validate` on its compiled MIDI from the base programs of fb5dd0b012 and from this branch's build; it names the folder of the raw lists, C:/GIT/MidiGenesis-tmp/committed-plans-4163/. Compared as sets of lines per plan, every added line is `warning [score.overlap_across_tracks] ...`, `note [import.track_split_by_channel] ...` or one `note [import.tempo_inside_bar] ...` per plan, and no base line is removed or changes its label.
- **SC-005**: On the file of US3 scenario 4, validate prints each of the three losses once as `warning [code]` before the one tempo note line, analyze prints `lost:` once for each of the three losses in its error output, no `note:` for them and one tempo note line, and the Studio (which keeps release velocity, so two losses) names the losses before the one tempo sentence, counts only warnings and names a tempo change once.

## Assumptions

- The CHART reads metrics of the song (src/analysis/chart_analysis.cpp reads analysis.h), not the song check, brief findings or import lines; FR-006 keeps every metric's input as it is.
- The ten checks of research's planted set that work today keep their behaviour (SC-003).
- MG-1606 (pending) owns the import of a song by a musician; the split line here is the one its notes say comes with MG-4163.
