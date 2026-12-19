# Feature Specification: The export writes the song as LilyPond and ABC notation

**Feature Branch**: `feat/w1-g021-export`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1524 AC-3: Export writes a LilyPond file and an ABC file for the song; the ABC file has its `K:` header and parses, and
the LilyPond file compiles without errors. Test `backlog.cap_0173.ac03_export_lilypond_and_abc` [fail: The ABC file omits the `K:` header,
so parsers reject it.]

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (autonomous run).

- Q: How are black keys spelled? → A: As sharps (ABC `^C`, LilyPond `cis`); every ABC note carries its accidental (`^`, `=`) so the
  pitch never depends on the key signature or on an earlier note in the bar.
- Q: Are velocities, articulations or controllers written? → A: No; both formats get pitches and rhythm only. The MusicXML score
  stays the file for dynamics. This is stated in a comment line at the top of each file.
- Q: How are tempo and metre changes written? → A: At the bar where they take effect: ABC inline fields `[M:3/4]`, `[Q:1/4=100]`;
  LilyPond `\time` and `\tempo` in every staff at that bar. A tempo change inside a bar moves to the start of that bar and counts as
  moved to the grid.
- Q: Which clef does a voice get? → A: Bass clef when the average pitch of its notes is below middle C (60), otherwise treble.
- Q: How is a voice named? → A: After its part (`Bass`, `Bass 2` for a further voice); the ABC `V:` id is a number, the name goes in
  `name="..."`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Notation files beside the MIDI (Priority: P1)

A musician exports a song as a bundle and asks for text notation too. The bundle then also holds `score.ly` (LilyPond, for engraving a
printed score) and `score.abc` (ABC, for folk-tune tools and quick sharing). Both carry the title, metre, tempo, key and every pitched
part; the ABC file opens in an ABC reader and the LilyPond file engraves without errors.

**Why this priority**: musicians share and print scores in these two text formats; MusicXML alone does not reach the ABC tools, and
LilyPond users want a source they can edit.

**Independent Test**: export a song with the option, read `score.abc` back with an ABC reader and compare its notes with the song,
and engrave `score.ly` with LilyPond when it is installed (otherwise check its structure: balanced blocks, valid durations, full bars).

**Acceptance Scenarios**:

1. **Given** a song in D minor, 3/4 at 96 BPM with a melody and a bass part, **When** it is exported with text notation, **Then** the
   bundle holds `score.ly` and `score.abc`, and both are listed among the bundle's files.
2. **Given** `score.abc`, **When** it is read, **Then** its header has `X:`, `T:`, `M:3/4`, `L:1/16`, `Q:1/4=96` and, as the last header
   field, `K:Dm`; an ABC reader accepts it and reads every note of the song with the same pitch, start and length (on a sixteenth grid).
3. **Given** `score.ly`, **When** LilyPond (2.24 or newer) is installed and engraves it, **Then** it finishes with exit code 0 and no
   error line; **When** LilyPond is not installed, **Then** the structural check passes and the test says that LilyPond was not run.
4. **Given** the same song exported without the option, **When** the bundle is compared with one written before this feature, **Then**
   it is byte-identical and holds no `score.ly` or `score.abc`.

### Edge Cases

- Notes off the sixteenth grid are moved to the nearest sixteenth (start and end); a note that would vanish keeps one sixteenth. The
  number of moved notes is printed, never hidden.
- Overlapping notes of one part are written as further voices of that part (each voice plays one note at a time), so no note is cut.
- Notes crossing a bar line are split at the bar and tied (`-` in ABC, `~` in LilyPond).
- Drum parts (MIDI channel 10, or the role drums or percussion) are left out of both files (ABC and LilyPond pitch names do not fit drum sounds) and the left-out parts are printed.
- A song without pitched notes: the option is refused with a message and nothing of the bundle is written (`notation.empty`).
- A metre whose bar is not a whole number of sixteenths (for example 7/32) is refused (`notation.meter`), nothing written.
- A song key with a scale other than major, minor or a church mode is written with the key of its third (minor third: minor, else major),
  and the change is printed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis export SONG --dir DIR --text-notation` MUST write `score.ly` and `score.abc` into the bundle beside its other
  files, and list them as bundle files.
- **FR-002**: `score.abc` MUST start with the header fields `X:1`, `T:<title>`, `M:<metre>`, `L:1/16`, `Q:1/4=<bpm>` and end the header
  with `K:<key>`; each pitched part (and each further voice of it) is one `V:` voice.
- **FR-003**: `score.ly` MUST be a LilyPond 2.24 file: a version line, a header with the title, and one score with one staff per voice,
  each with clef, key, time signature and tempo, the notes in absolute pitch, and a bar check at every bar line.
- **FR-004**: Both files MUST hold every note of every pitched part at its pitch, start and length after rounding to the sixteenth grid,
  including tempo and metre changes at bar lines.
- **FR-005**: Without `--text-notation` the bundle MUST stay byte-identical to the bundle without this feature.
- **FR-006**: Refusals (`notation.empty`, `notation.meter`) MUST write nothing and exit 6 (the bundle export's refusal code) with the
  code in brackets in the message.
- **FR-007**: The command MUST print one line `text_notation: score.ly score.abc voices=<n> moved_to_grid=<n> drums_left_out=<n>
  key_changed=<0|1>` after a successful export with the option.
- **FR-008**: The test `backlog.cap_0173.ac03_export_lilypond_and_abc` MUST check FR-001..FR-004 and FR-006: the `K:` header, the ABC
  read-back through the product's ABC reader, and LilyPond engraving when LilyPond is on the PATH, otherwise the structural check, saying
  which one ran.

### Key Entities

- **Notation voice**: one part (or a further voice of it), its clef, and its notes on the sixteenth grid with ties at bar lines.
- **Text notation report**: counts printed by the command (voices, notes moved to the grid, drum parts left out, key changed).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the test song, 100% of its pitched notes are read back from `score.abc` with the same pitch, start and length.
- **SC-002**: `score.abc` has exactly one `K:` line in the header, after `X:`, `T:`, `M:`, `L:` and `Q:`.
- **SC-003**: Every bar of every voice in `score.ly` adds up to the bar length of its metre; LilyPond, when installed, reports 0 errors.
- **SC-004**: Without the option, 0 bytes of the bundle change.

## Assumptions

- The option belongs to the bundle export (`midigenesis export --dir`); other exports (production MIDI, the studio) can offer it later
  through the same writer.
- The sixteenth grid is the finest step written; finer rhythm (triplets, thirty-seconds) is rounded and counted, as MusicXML export
  already reports what it cannot carry.
- LilyPond is not installed on the build machines today; the test engraves when it finds LilyPond and otherwise runs the structural check
  (constitution V: the result names which check ran). No download.
