# Feature Specification: Rescuing a song into one file says what is left behind

**Feature Branch**: `feat/spec-ahead-4` | **Created**: 2026-12-22 | **Status**: Draft
**Input**: MG-1624 (CAP-0225 AC-6): rescuing a project file warns that workspace-only history and drafts are not kept. Test
`backlog.cap_0225.ac06_rescue_warns_what_is_lost`.

**On main**: the rescue export (`midigenesis_ws export DIR --out song.mgproj`, also `.mid` and `.json`; the studio command family's
`snapshot --out`; the studio's recovery dialog "Export...") writes one version's music and reports only its size. Nothing says that the
earlier versions, the drafts and other branches, and pending proposals stay only in the workspace. The whole-song archive (`.mgarchive`)
keeps everything and is not affected.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Where does the note go on the command line? → A: The text goes to the error stream (as the MIDI export report does), so standard output
  stays the same; with --json the counts are a `not_kept` object in the result
- Q: Should the export ask for confirmation first? → A: No: the export only reads and writes a copy; a warning is enough and keeps scripts
  working. The studio window shows the note after the file was written (Session 2026-12-31, FR-007)
- Q: What counts as "other versions"? → A: Every stored version except the exported one, across all branches; branches are counted apart from
  main (drafts and others), and pending proposals are those waiting for review. More on 2026-12-31: a change that is in the file but in no
  version, and the empty first version

### Session 2026-12-31

- Q: May the note say that the workspace holds nothing else? → A: No. It names what was looked for and not found, and says that briefs,
  prompts and settings are not in the file; a person may delete the folder after reading it
- Q: Do saved song texts that are in no version count? → A: Yes, as saved drafts. A saved text that says the same as the plan of the
  version on its branch does not count (the rule of MG-1638)
- Q: What if something can't be read or counted? → A: The note says that there may be more than was counted and to keep the workspace; when
  the note itself can't be made, that is said instead. The export still counts as done
- Q: Which counts are shown? → A: In the sentence only those above zero, with singular and plural words; in the JSON all of them
- Q: Does a studio command on a loaded file (`--input`) carry the note? → A: No; that song has no song workspace. Only with `--project`
- Q: Which exports carry the note? → A: Those that rescue a version from the song folder, and every project file. A MIDI or MusicXML file
  made with File > Export or `studio export` is for other programs; whether it should carry the note too is left to the owner
- Q: What if the copy holds a change that could not be stored? → A: Then the file holds no stored version, and every stored version counts
  as another one, the last one too. That is the case the recovery copy is made for: saving failed
- Q: Does the empty version that every song starts with count? → A: It is in the count, but as the only other version it is not named,
  because nothing is lost with it; the note then says that no other versions with music were found. An empty version that came later counts
  like any other
- Q: Which ways to a one-version file does a person have in the window? → A: Two: Export in the recovery question and Edit > Save Recovery
  Copy. There is no Save As for a song in a song folder; File > Save stores a version there and writes no file
- Q: Do archived branches count? → A: The branch itself doesn't; its versions and saved drafts do
- Q: Who builds the studio window part? → A: This feature: the note is shown after the file was written, in the status line and as one notice

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person knows what a one-file rescue leaves behind (Priority: P1)

A musician's workspace is damaged. They rescue the song into a project file. The rescue says, in plain words and with numbers, that the
file holds only this version's music and that, for example, 23 earlier versions, 2 drafts and 1 pending proposal stay only in the workspace,
and that a whole-song archive keeps them.

**Why this priority**: a person who thinks the project file is the whole song may delete the workspace and lose its history.

**Independent Test**: a workspace song with several versions, one draft branch and one pending proposal is exported to a project file; the
note names each count; a song with one version and no drafts gets a note that none of these were found.

**Acceptance Scenarios**:

1. **Given** a song with 4 versions on main, 1 draft branch and 1 pending proposal, **When** it is exported to a project file, **Then** the
   rescue note says 3 other versions, 1 draft or other branch and 1 pending proposal are not in the file, and names the archive as the way
   to keep them.
2. **Given** the same song, **When** `midigenesis_ws export` writes it to a MIDI file or a score text, **Then** the same note appears.
3. **Given** a song with one version and nothing else, or with only the empty first version beside it, **When** it is exported, **Then** the
   note says that no other versions with music, saved song-text drafts or pending proposals were found, and that anything else there (briefs, prompts, settings) is not in the file.
4. **Given** the same song, **When** it is exported as a whole-song archive, **Then** no such note appears.
5. **Given** an export asked for machine-readable output, **When** it runs, **Then** the counts appear as named fields beside the text.
6. **Given** a song with one version and a saved song text that is in no version, **When** it is exported, **Then** the note counts that
   saved draft.
7. **Given** a saved draft that can't be read, **When** the song is exported, **Then** the note says so and that there may be more than was
   counted.
8. **Given** a workspace song in the studio window, **When** the person chooses Edit > Save Recovery Copy or picks Export in the recovery
   question, **Then** the file is written and the window shows the same note.
9. **Given** the same song, **When** `studio export --format mgproj` writes it, **Then** its answer has the same note and the written
   manifest doesn't; **When** it is a dry run, or the format is mid or musicxml, **Then** there is no note.

10. **Given** a workspace song whose last change could not be stored, **When** the person saves a recovery copy, **Then** the copy holds the
   change and the note counts the last stored version with the others.

### Edge Cases

- A refused export (bad path, existing file) writes nothing and shows no note.
- Exporting an earlier version (not the head): the note counts versions after it too ("other versions").
- A read-only workspace (open elsewhere) still exports, with the note.
- More versions than one history page holds (1000): every stored version is counted.
- A song text that is being typed is stored at the next save point. Until then it is no saved draft and is not counted; the file doesn't hold
  it either.
- A draft branch counts also when the exported version is its newest one: the file holds the music, not the branch.
- A damaged draft under a newer, empty saved draft: still named as not readable.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: These one-version exports MUST report what stays only in the workspace: `midigenesis_ws export` (project file, MIDI, score
  text), `studio snapshot --project ... --out`, `studio export --format mgproj`, and the window's ways of FR-007. The MIDI and MusicXML
  files of File > Export and of `studio export` carry no note, because nobody takes such a file for the whole song. The note gives the number of other
  versions (each stored version counted once, even when several branches share it), of drafts and other branches, of saved
  song-text drafts, and of pending proposals.
- **FR-002**: When any of these is counted, the note MUST say that a whole-song archive keeps it.
- **FR-003**: When none of these are found, or only the empty first version, the note MUST say that, and MUST NOT say that the workspace holds nothing else; it is never silent.
- **FR-004**: The whole-song archive export MUST NOT carry the note.
- **FR-005**: The exported bytes MUST be unchanged; only the report changes. Stored workspaces are untouched (the export opens read-only).
- **FR-006**: When a count may be too low (a draft or a version that can't be read, a counting limit reached) the note MUST say that there
  may be more than was counted and to keep the workspace.
- **FR-007**: The studio window MUST show the same note after a project copy of a workspace song was written, in both ways a person has:
  the recovery question's Export and Edit > Save Recovery Copy; a copy that was not written shows none, and a song without a workspace shows none.
  When the copy holds a change that no version holds, every stored version counts as another one.
  The file of a kept edit (the offer to save it as a file) carries no note: it holds another song than the version shown, and
  the edit itself stays kept until the person decides about it.

### Key Entities

- **Rescue note**: the counts of other versions, drafts and other branches, saved song-text drafts, unreadable drafts and pending proposals,
  whether the count is complete, plus one plain text.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted song, the note's three counts equal the song's real counts (3, 1, 1); each of the 3 formats of `midigenesis_ws export`
  (project file, MIDI, score text), `studio snapshot --project` and `studio export --format mgproj` gives the counts of the song it wrote.
- **SC-002**: The exported file is byte-identical to today's export of the same version.
- **SC-003**: Planted faults (note missing; counts off by one; note on the archive) make the test fail.
- **SC-004**: In the window, each of the two ways to write a one-version copy gives exactly one notice with the note, Save Recovery Copy
  through its menu command; in the planted song with 3 stored versions and one change that could not be stored the note says 3.

## Assumptions

- Song kinds: workspace songs (a classic .mgproj has no history or drafts, so it has nothing to warn about).
- "Rescuing a project file" means exporting one version of a workspace song to a single file; the archive is the full rescue.
- The studio's "Export song" (MIDI and audio of the parts for other programs) is no rescue and carries no note.
- Offline; no provider calls or spend; no metric registry rows.
