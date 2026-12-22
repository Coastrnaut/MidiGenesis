# Feature Specification: Guided export on the command line (MG-1528)

**Feature Branch**: `feat/r7-g092-export`
**Created**: 2026-12-22
**Status**: Draft
**Input**: CAP-0173 part 7 (AC-7, with AC-8 merged into it): a command-line guided export asks the same questions as the
studio's guided export and writes the same files for the same answers. Test
`backlog.cap_0173.ac07_cli_guided_export_matches_studio`; fail case: the command line skips a question the studio asks.

## Clarifications

### Session 2026-12-22

- Q: When the person answers yes to audio previews, which instruments play them? → A: the built-in instruments (the studio's route when no SoundFont is chosen); no audio device is opened, and a render failure is reported while the MIDI files are still written.
- Q: Does the command also take its answers from a file or flags, without questions? → A: No; answers come only from standard input (a script pipes them in), so the questions cannot be skipped.
- Q: How does each question appear, so a transcript can be compared with the studio? → A: one line per question, `<question text>? [Y/n]` or `[y/N]` showing the default, in the shared list's order, then `Name [<default name>]:`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export a song by answering the studio's questions in a terminal (Priority: P1)

A musician who works in a terminal (or a script) wants the same guided export the studio offers under
File > Guided export: they answer the same questions in the same order and get the same files.

**Why this priority**: it is the whole feature (AC-7).

**Independent Test**: export one planted song twice with the same answers, once through the studio dialog and once
through the command line, into two empty folders; the two folders hold the same file names with the same bytes.

**Acceptance Scenarios**:

1. **Given** a song and an empty folder, **When** the person runs the guided export command and answers every question
   with its default, **Then** the command asks, in order, the seven studio questions (full song MIDI; one MIDI file per
   track; stem metadata and DAW import checklist; audio previews; no program changes; leave out muted tracks; one folder
   of clips per section) and the name question, lists the files it will write, and writes exactly the files the studio
   writes for the same answers, byte for byte.
2. **Given** the same song, **When** the person answers some questions differently from the default (for example no
   per-track files, leave out muted tracks), **Then** the written files equal the studio's files for those answers.
3. **Given** a folder that already holds files the export would replace, **When** the person answers the replace
   question with no or with nothing, **Then** nothing is written and the command says so; with yes the files are
   replaced as in the studio.

### User Story 2 - A missing question is caught (Priority: P1)

The project needs proof that the command line and the studio ask the same questions, so a question added to the studio
and forgotten on the command line (or the reverse) fails a test.

**Independent Test**: the test compares the command line's questions (text and default, in order) with the studio
dialog's choices, and a planted run of the command that skips one question is reported as different.

**Acceptance Scenarios**:

1. **Given** the studio dialog and the command line, **When** their question lists are compared, **Then** both hold the
   same questions, with the same text (without the keyboard mnemonic) and the same default, in the same order.
2. **Given** a planted copy of the command's transcript with one question left out, **When** it is checked against the
   studio's list, **Then** the check fails and names the missing question.

### Edge Cases

- A song without sections: the studio greys out the section-clips choice; the command line still asks the question but
  says the song has no sections and treats the answer as no, so the files written stay the same as the studio's.
- An answer that is not y, yes, n, no or empty is refused and the question is asked again (at most three times, then
  the command stops with a usage error and writes nothing).
- Standard input ends before every question is answered: the remaining questions take their defaults, the replace
  question takes no.
- Nothing selected: the command says "Nothing is selected to export." (the studio's text) and writes nothing.
- Audio previews: the command opens no audio device; when the person answers yes, the previews are rendered with the
  built-in instruments; a render failure is reported while the MIDI files are still written (the studio's rule).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST hold one list of the guided export questions (a key, the question text and the default
  answer per question), used by the command line and checked against the studio dialog.
- **FR-002**: A new command `midigenesis export-guided FILE --dir DIR` MUST ask every question of that list on standard
  output in order, one line each (`<question text>? [Y/n]` or `[y/N]`, showing the default), read each answer from
  standard input only (y/yes, n/no, empty for the default; no flag or answer file skips a question), then ask
  `Name [<default name>]:` (empty for the song title, as in the studio).
- **FR-003**: The command MUST list every file it will write, mark the ones that already exist, and ask before replacing
  existing files, with no as the default.
- **FR-004**: The command MUST write through the same assistant export the studio uses, so that for the same song,
  folder, name and answers the written file names and bytes equal the studio's.
- **FR-005**: The studio dialog's behaviour, the files it writes and every existing command MUST stay unchanged.
- **FR-006**: The test MUST compare the studio dialog's choices (text without mnemonic, default, order) with the shared
  list, drive the dialog and the command with the same answers into two folders and compare names and bytes, and include
  a planted contrast (a command transcript missing one question) that fails.
- **FR-007**: The command is offline: it calls no provider and writes only into the chosen folder.

### Key Entities

- **Guided export question**: key, question text, default answer.
- **Guided export answers**: one yes/no per question plus the name; they map one to one to the studio's choices.

## Success Criteria *(mandatory)*

- **SC-001**: For the planted song (three tracks, one of them muted), 2 answer sets produce identical file lists and
  bytes from the studio and from the command line (0 differing files): all defaults; and the changed set per-track MIDI
  no, no program changes yes, leave out muted tracks yes (every other answer its default).
- **SC-002**: The command asks 7 of 7 studio questions plus the name, in the studio's order, with the studio's defaults.
- **SC-003**: The planted transcript with one question removed is reported as different, naming the missing question.
- **SC-004**: Existing export tests and golden files pass unchanged.

## Assumptions

- The studio's dialog (MG-524 and later) is the reference: its seven check boxes and its name field are the questions.
  The folder is given on the command line (`--dir`), as the studio's folder field is a path, not a yes/no question.
- "The format question" of the fail case is the set of output kinds (full song MIDI, per-track MIDI, stems, audio,
  clips); there is no separate file format choice in the studio's guided export.
- The test runs offline under the offscreen Qt platform; audio previews are answered no in the test.
