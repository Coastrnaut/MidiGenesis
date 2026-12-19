# Feature Specification: The studio's production MIDI export equals `midi-export`, report included

**Feature Branch**: `feat/w1-g021-export`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1517 AC-1: Choosing production MIDI in the studio export dialog writes the same production files and report that
`midigenesis midi-export` writes for the same song. Test `backlog.cap_0172.ac01_studio_export_production_midi` [fail: The studio
export writes the plain SMF bundle when production MIDI is chosen.] Carried: MG-1786 AC-2 (the CLI production MIDI export equals the
studio export for the same revision, file for file; fail: the CLI omits the tempo map track), covered by the same comparison.

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Where does the studio show the report lines? → A: In the dialog's status text under the success message, one line each,
  headed by the same "export_report: <song file> items=<n>" line the command prints; the window's status bar keeps its one-line summary.
- Q: Do audio previews or section clips take part in the comparison? → A: No. They are other items; the test ticks the song file,
  the track files and the stem metadata only (the production items).
- Q: Which `midi-export` call is the reference? → A: `midi-export SONG --dir PARENT --name NAME` with no other flag, where NAME is the
  name the dialog uses; the dialog's defaults (program changes on, muted tracks kept) are the command's defaults.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Production MIDI from the studio is the same as from the command line (Priority: P1)

A musician exports a song from the studio's guided export dialog with the production MIDI items (song file, one file per track,
stem metadata). A collaborator exports the same song with `midigenesis midi-export`. Both folders hold the same files with the
same bytes, and both show the same export report (every note the MIDI writer rewrote and every key it approximated).

**Why this priority**: a person who switches between the studio and the command line must get the same files to import in a DAW;
a hidden difference (a missing tempo map track, a plain bundle instead of the production files) breaks the DAW session.

**Independent Test**: export one song both ways into two empty folders and compare the file lists, the bytes of every file and the
report lines.

**Acceptance Scenarios**:

1. **Given** a song with a tempo change, a key change and two notes of the same key that overlap, **When** the person chooses the
   song file, the track files and the stem metadata in the studio export dialog and exports, **Then** the folder holds exactly the
   files `midigenesis midi-export` writes for that song with the same name (song file, `stems/NN-<track>.mid`, `stems.json`,
   `daw_import_checklist.md`), byte for byte, and no file of the plain bundle (`full_composition.mid`, `composition.json`,
   `score.musicxml`).
2. **Given** the same export, **When** it finishes, **Then** the studio shows the export report lines of the song file, and they are
   the same lines, in the same order, that `midi-export` prints for it.
3. **Given** a song whose MIDI writer rewrites nothing, **When** it is exported from the studio, **Then** no report line is shown and
   the status says the export finished.
4. **Given** the song file written by the studio, **When** it is read back, **Then** it has the conductor (tempo map) track first, as
   the command-line file does.

### Edge Cases

- The person ticks only some items (for example the track files only): the studio writes exactly those files, each one byte-identical
  to the same file of the command-line export; the report is still shown, because it describes the song file the export built.
- The export is cancelled at the replace question: nothing is written and no report is shown.
- Muted tracks left out (both sides with the same choice): both exports leave out the same tracks.
- The export fails (a write error, a refused folder): the dialog shows the failure as today and no report lines, because no
  song file was written; the command exits with its error code and prints no report either.
- Report lines are compared exactly as text, including their order; a missing, extra or reordered line fails the test.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio's guided export MUST produce its song file, track files and stem metadata through the same production export
  that `midigenesis midi-export` uses, with the same options for the same choices (name, muted tracks, program changes).
- **FR-002**: The result of the guided export MUST carry the export report of the song file (rewrites and key approximations) that
  the production export built.
- **FR-003**: The studio MUST show that report in the dialog's status text as the same lines `midi-export` prints (the
  `export_report: <song file> items=<n>` head line, then one line per rewrite or approximation, in the same order), and nothing when it is empty.
- **FR-004**: Every file the guided export writes for the production items MUST be byte-identical to the file of the same relative
  name written by `midigenesis midi-export` for the same song and name.
- **FR-005**: The guided export MUST NOT write any file of the plain bundle (`full_composition.mid`, `composition.json`, `score.musicxml`,
  `export_report.json`) when production items are chosen.
- **FR-006**: The test `backlog.cap_0172.ac01_studio_export_production_midi` MUST check FR-001..FR-005 on a song whose report is not
  empty, and MUST fail when the studio side writes the plain bundle or when the report lines differ.

### Key Entities

- **Production export folder**: `<name>.mid`, `stems/NN-<track>.mid`, `stems.json`, `daw_import_checklist.md`.
- **Export report of the song file**: the list of rewrites and key approximations of the written song file, shown as text lines.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the test song, 100% of the files of the two exports have the same relative names and the same bytes.
- **SC-002**: The report lines of the two exports are equal, line for line, and there is at least one line.
- **SC-003**: Zero plain-bundle files appear in the studio's production export folder.

## Assumptions

- "Choosing production MIDI" means ticking the song file, track files and stem metadata items of the guided export dialog (File >
  Guided export); audio previews and section clips are separate items that the command line writes with other flags and are not part
  of the comparison.
- The comparison runs on the core export functions that the dialog and the command call (the dialog adds no file of its own), so the
  test needs no window; the dialog's display of the lines is checked by reading its status text in the existing dialog test style.
- `midi-export` is run with the same name the dialog uses (the song title, made file-safe).
