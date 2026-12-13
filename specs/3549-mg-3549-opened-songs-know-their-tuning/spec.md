# Feature Specification: Opened songs know their low tuning

**Feature Branch**: `feat/b1000-album-app`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3549: a song read from a song text or a MIDI file names no tuning, so a bass that plays C1 or D1 is reported as too low, and functions that borrow notes lift them by an octave. The
tuning follows from the lowest notes of bass and guitars; the person can change or remove it.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which parts decide? → A: Electric and acoustic basses and guitars: General MIDI programs 33 to 38 for a bass and 25 to 32 for a guitar (counted from 1). A synth bass or a sub decides nothing.
- Q: How low is low, and how many notes are needed? → A: The fourth lowest note of a part decides. Up to three lower notes are strays: they are reported as before. Notes below C1 (bass) or C2
  (guitar) do not count, because no tuning of the app reaches them.
- Q: Which tuning? → A: The highest one whose open string is not above that note: Drop D, Drop C sharp or Drop C. Of several parts the lowest tuning counts for the song.
- Q: And when the fourth lowest note is within the usual range? → A: Nothing is set and nothing is said.
- Q: How does the person hear of it? → A: One remark where the song is opened: status line and tool tip in the app, warning list of a workspace import, remark of the command line.
- Q: How is it changed? → A: Edit > Tuning in the app, `studio edit tuning` on the command line; one step in Undo, one version in a workspace. "Standard" removes it.
- Q: What about a sub that goes down to B0? → A: In a song read from a file, a synth sound in the role of a bass may go down to B0 without a report. It has no strings. Other songs stay as they are.

### Session 2026-12-13

Found with `/speckit-clarify`; answered with documented, reversible defaults (no owner question needed).

- Q: What about projects that were saved before this feature? → A: They stay as they are. The rule looks at a song only when a song text or a MIDI file is read.
- Q: May the person choose a tuning that is too high for the notes, or change it while tracks are locked? → A: Yes. The tuning is a setting of the song and changes no note, so locks do not stop it. Notes below the chosen tuning are reported as too low.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Open a low song without false reports (Priority: P1)

The musician opens a metal song whose bass plays C1 and whose guitars play C2.

**Why this priority**: a riff that the app calls wrong, or lifts by an octave, can't be worked on.

**Independent Test**: open a made-up song with such a bass and check it.

**Acceptance Scenarios**:

1. **Given** a song text or MIDI file whose picked bass plays C1 at least four times, **When** it is opened, **Then** the song has the tuning Drop C, one remark says so, and no note of the bass is
   reported as too low.
2. **Given** the same song with a sub bass at B0, **When** it is checked, **Then** the sub is not reported, and it did not decide the tuning.
3. **Given** the opened song, **When** the person sets the tuning to Drop D or Standard, **Then** the song has that tuning, and one Undo brings the old one back.

### User Story 2 - Ordinary songs stay as they are (Priority: P1)

The musician opens a song in standard tuning, in which one or two notes are too low by mistake.

**Why this priority**: a wrong guess would hide real mistakes.

**Independent Test**: open songs with no, one and three notes below E1.

**Acceptance Scenarios**:

1. **Given** a song whose bass stays at or above E1, **When** it is opened, **Then** it has no tuning and there is no remark.
2. **Given** a bass with three notes below E1, **When** it is opened, **Then** it has no tuning and the three notes are reported as before.
3. **Given** a command that only compares or measures a low file, **When** it reads the file, **Then** its numbers are the same as before this feature.

### Edge Cases

- The usual lowest note is E1 for a bass and E2 for a guitar. A song in which only the guitars go below it gets its tuning from them.
- A bass with two notes on C1 and two on C sharp 1: the fourth lowest is C sharp 1, so Drop C sharp; the two C1 are reported.
- A five-string bass with many B0: they do not count; the notes from C1 on do.
- A file that names no sounds: the sounds come from the track names (MG-3552) before the tuning is looked for.
- A low song for which the person chose Standard is exported as MIDI and opened again: a MIDI file holds no tuning of the app, so the rule sets it again, with the remark.
- A song that the app makes from such a song (song from source, a new part): the tuning goes with it.
- A stale version of the song: refused as every other change. Locks do not stop a change of the tuning, because no note changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Opening a song text or a MIDI file MUST set the tuning by the rule above, and only then: in the app, when it is brought into a workspace (`import`, `studio ... --input`), and in the
  `midigenesis` commands that go on working with the song (for example `midi-export`, `shape`, `song-from-source`).
- **FR-002**: One remark MUST name the tuning and how to change it.
- **FR-003**: The person MUST be able to set, change and remove the tuning of any song in the app and on the command line, as one step.
- **FR-004**: In a song read from a file, a synth sound in the role of a bass MUST have the range from B0 on.
- **FR-005**: Notes MUST never be changed by this. No network, no new dependency.
- **FR-006**: Readers that only compare or measure files (lane export of other programs, adherence, comparison with a re-imported file) stay as they are.

## Success Criteria *(mandatory)*

- **SC-001**: A song with bass C1 and guitar C2 gives 0 reports of too low notes after opening; the same notes without the tuning give at least one.
- **SC-002**: Songs with 0 to 3 notes below E1 get no tuning and no remark.
- **SC-003**: Two opened versions that differ only in the tuning have the same notes.

## Assumptions

- Evidence: `core.opened_song` and a case in the studio window test; written and compiled, not run. The run is deferred to the final test run.
- The list of command names for the app and the command line (parity map, generated catalogs) is kept by the lead.
