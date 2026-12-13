# Feature Specification: MG-3545 Open and edit song texts

**Feature Branch**: `feat/b1000-album-app` | **Created**: 2026-12-12 | **Status**: Draft

**Input**: the owner wants sources that can be edited and iterated on. The 26-track industrial songs are written as `source.txt` in a small text format. The app must open such a file as a song that can be edited, saved and exported like any other.

## Background

Today `build_song.py` turns a song text into a MIDI file, and only that MIDI file can be opened. The text format and its tools live outside this repository (`FORMAT.md`, `build_song.py`, `lanes.py`, `kit.py`). They are the reference; nothing of the owner's songs is copied here.

## Clarifications

### Session 2026-12-12 (autonomous defaults, reversible)

- Q: A direct reader into the score, or a translation to MGL? → A: A direct reader. The format has exact notes at fractions of a step, bends, swells, derived lanes and a small random looseness; MGL has no words for half of it, so a translation would change the notes.
- Q: How close must the result be? → A: Starts, lengths, keys and loudness of every note equal those in the MIDI file that `build_song.py` writes from the same text, including the looseness, which follows from the seed. Bends, controllers, tempo changes, metres and section names are equal too.
- Q: What does the app add? → A: The preview sound of each lane, and its volume and pan at the start, so that the song sounds balanced in the app. The MIDI file of `build_song.py` leaves them out, because they fight with the instruments in a DAW.
- Q: What about a line that can't be read? → A: It is left out, as `build_song.py` does, and reported with its number, its text and the reason. Remarks about lines that were read are kept apart from that.
- Q: Are parts of the older format (`PART` lines and two-letter lane names) read? → A: Yes; one of the owner's songs uses them.
- Q: A menu entry of its own? → A: No. File > Open and File > Import MIDI accept `.txt` files as well, so nobody has to search for it.
- Q: What about notes a text asks for outside the range of MIDI, or notes that ring on after the end? → A: `build_song.py` leaves the first out without a word and writes the second past the end of the file. The reader leaves the first out too and says how many; the second stop where the song ends, with a remark.
- Q: Can the app write a song text? → A: No, only read. See "Writing back" below.

## User Scenarios & Testing

### User Story 1 - Open a song text and go on working (Priority: P1)

The musician opens `source.txt` and sees the song with its 26 named tracks and its sections.

**Independent Test**: open an invented song text and compare with the MIDI file of `build_song.py`.

**Acceptance Scenarios**:

1. **Given** a song text, **When** it is imported in the studio window, with `midigenesis` or into a workspace, **Then** the song has 26 tracks with the lane names, in lane order, empty ones included.
2. **Given** the same text built by `build_song.py`, **When** both are compared, **Then** all notes, bends, controllers, tempos, metres and section starts are equal.
3. **Given** an opened song text, **When** it is changed, saved and exported, **Then** this works as for an imported MIDI file, and the text file itself is unchanged.

### User Story 2 - Nothing disappears silently (Priority: P1)

**Independent Test**: a text with planted mistakes.

**Acceptance Scenarios**:

1. **Given** a text with an unknown word, a wrong note name and a wrong bar, **When** it is opened, **Then** each of these lines is reported with its number and reason, and the rest is read.
2. **Given** a text without one playable note, **When** it is opened, **Then** it is refused and the open song stays as it is.
3. **Given** a text file that is no song text, **When** it is opened, **Then** it is refused with a sentence that says so.

### Edge Cases

- A file, line, repetition or song beyond the limits is refused or reported, never worked on without end.
- Two notes of one key that meet: the first ends 4 ticks before the second, as `build_song.py` does; a note with less than 5 ticks left is dropped and counted in a remark.
- Short lines that ask for very much work (many `DROP`, `CLEAR` or `BARS` lines on a large pattern, repetitions in each of many lines, derived lanes over many notes): all of this is counted together.
- A length, unit, step, gesture or fade above 100,000: the line is reported; nothing is calculated with it.
- A project is open when a song text or a MIDI file is opened: Save then asks for a place. It never writes over that project.
- A text without `END OF SONG`: read to its end, with a remark that it may be cut off.
- Windows, Unix and old Mac line ends and a byte order mark are accepted.

## Requirements

- **FR-001**: The reader MUST understand every statement of `FORMAT.md`, and `PART` lines and two-letter lane names of the older format.
- **FR-002**: The song MUST have the 26 lanes as tracks in fixed order with their names, roles, preview sounds and start volume and pan; `SOUND` lines change these.
- **FR-003**: Notes, bends, controllers, tempos, metres and section starts MUST equal the output of `build_song.py`.
- **FR-004**: Every line that is left out, wholly or in part, MUST be reported with number, text and reason; remarks are marked as such.
- **FR-005**: A song text MUST open through the studio menu, through `midigenesis` commands that read a song file, and through the one Song Workspace Service (`workspace import`, `studio --input`).
- **FR-006**: The scale of the `KEY` line MUST become the key of the song when the theory library knows it; otherwise a remark says that it was not taken over.
- **FR-007**: Limits: 4 MiB, 100,000 lines, 64 KiB for a line after its repetitions are written out, 4,000 bars, 1,000,000 notes and controllers, 100,000 steps for a length, and one limit of 300 million simple steps of work for reading and playing together. Beyond them the file is refused with the limit, or the line is reported.
- **FR-009**: Opening a song text or a MIDI file in the studio window MUST detach the song from the project file that was open before.
- **FR-008**: The file MUST only be read. Text in it is data and is never run or followed.

## Writing back (not built)

A song text holds patterns, repeats and derived lanes; a song holds only the notes. Writing a text again would need: (1) for every note the line and pattern it came from, kept through all edits; (2) a rule for a note that was changed in one repeat only: a new pattern, or `N` lines over the repeat; (3) the looseness taken out again, which needs the seed and the same order of notes; (4) comments and layout kept from the original text. The honest simple form would be one that writes only `N` lines per bar: exact, but no longer pleasant to edit. This is a feature of its own.

## Success Criteria

- **SC-001**: For two invented songs that use every statement of the format, all notes and controllers equal those of the MIDI file from `build_song.py`, 0 differences.
- **SC-002**: A song in which one note is moved by one tick fails the comparison.
- **SC-003**: Each of the planted mistakes is reported with its line number; the number of reported lines equals the number planted.
- **SC-004**: A text with nested repetitions that would grow beyond the limit is answered within 1 second.
- **SC-005**: Each of four texts that ask for billions of steps in short lines is refused, and a length of 38 digits in each kind of line is reported with its line number.

## Assumptions

- Evidence: `midi.song_text` (tests/midi/song_text_check.cpp), and cases in the workspace import check and the studio window test; written and compiled, not run. The run is deferred to the final test run.
- The two expected MIDI files were made once with the owner's `build_song.py` from the two invented texts.
- Where `build_song.py` stops with an error, for example on a controller number above 127, the reader reports the line instead.
