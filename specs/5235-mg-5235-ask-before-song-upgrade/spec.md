# Feature Specification: Ask before an older song is upgraded

**Feature Branch**: `feat/mg-5235-ask-before-upgrade` (id MG-5235, spec folder `specs/5235-mg-5235-ask-before-song-upgrade`)

**Created**: 2026-12-27

**Status**: Draft

**Input**: MG-5235: "Today the studio raises an older song to version 12 the moment it is opened, without a word; afterwards every older
program refuses the song. It asks first." Source: the start check of studio 609765cd20
(`C:/GIT/MidiGenesis-tmp/start-check-0127/reading.txt`).

## Background (facts at 208525ac6c)

- A song is a folder with one song file. The file has a version number; this program writes version 12.
- When the studio opens a song file of version 1 to 11, it first keeps a verified copy in the song's folder `migration-backups` and then
  upgrades the file. It asks nothing and says nothing.
- A program that knows only version 11 refuses the upgraded song and leaves it unchanged. So a person who tries the new program once can't
  open the song in the older program any more, and doesn't know why.
- The command line does the same in commands that write into a song or make a copy of it. It says nothing about the upgrade either.
- Read-only opening of an older song doesn't exist: it is refused.

## Clarifications

### Session 2026-12-27 (documented defaults; reversible)

- Q: What happens when nobody can be asked? → A: The song isn't upgraded and isn't opened; the reason is said (W4). This also holds for program parts that open a song without a window.
- Q: Which question comes first? → A: The one about unsaved changes in the window, as for every opening. Then the read-only check of the song file, and only when the file is whole and older, this question. So nobody is asked about a file that can't be upgraded anyway.
- Q: Can the question name the exact folder of the copy? → A: No, its name holds the time of the upgrade. The question names the folder `migration-backups` of the song with its full path; the command line names the exact folder, because it speaks after the upgrade.
- Q: What does "unchanged" cover? → A: The bytes of the song file, and that no copy was made. The lock file and the database's own journal files can appear with any opening, as today.
- Q: Does the answer Don't open at the start of the program stay visible? → A: Yes. The status line shows it again after the window has built its pages, as for a failed opening.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The studio asks before it upgrades my song (Priority: P1)

A person has both an older and this version of MidiGenesis. They open an older song in this studio. Before anything in the song file
changes, the studio says what will happen, that older versions can't open the song afterwards, and where a copy will be. The person decides.

**Why this priority**: it closes the silent upgrade, which takes a song away from the older program without a word.

**Independent Test**: open a song file of version 11 through each way to open a song, answer Don't open, and compare the file's bytes.

**Acceptance Scenarios**:

1. **Given** a song of version 11 and the start screen, **When** the person opens it from the recent songs, **Then** the question comes
   before the song file or its folder `migration-backups` changes.
2. **Given** the studio is started with that song (`--workspace`), **When** the window is built, **Then** the same question comes.
3. **Given** the question, **When** the person presses Upgrade and open, **Then** the copy is made, the song is upgraded and opens writable,
   and the question comes once, not again for this opening or the next.
4. **Given** the question, **When** the person presses Don't open, Enter, Esc or closes the question, **Then** the song isn't opened, its file has
   the same bytes as before, no copy was made, and the studio says that the song wasn't changed.
5. **Given** another song with unsaved changes is in the window and the person answers Don't open, **When** the opening ends, **Then** that other
   song is still in the window.
6. **Given** a song of version 12 or a new song, **When** it is opened, **Then** the question doesn't come.
7. **Given** the person pressed Upgrade and open and the copy can't be made, **When** the opening ends, **Then** the song isn't upgraded and
   isn't opened, as today.

---

### User Story 2 - The command line says that it upgraded a song (Priority: P2)

A person or a script runs a command that writes into an older song or makes a backup or an archive of it. The command does its work as
before. One line on the error output says that the song was upgraded and where the copy is.

**Why this priority**: scripts must keep working, so there is no question; but the upgrade is no longer silent.

**Independent Test**: run such a command on a song of version 11 and compare the exit code, the output and the error output.

**Acceptance Scenarios**:

1. **Given** a song of version 11, **When** `midigenesis_ws backup` runs, **Then** the exit code and the output are as before, and the error output has
   one line that names both versions and the full path of the copy.
2. **Given** the same song afterwards, **When** the command runs again, **Then** the line doesn't come.
3. **Given** a song of version 11, **When** a command that only reads refuses it, **Then** the line doesn't come and the file is unchanged.
4. **Given** a song of version 11, **When** a trial run of a `midigenesis_ws studio` command works on a temporary copy, **Then** the line doesn't come,
   because the song itself isn't upgraded.

---

### User Story 3 - I find the way back (Priority: P3)

A person upgraded a song and wants it in the older program again. The guide shows the command and the menu entry that make a new song from the
copy, and says what is not in it.

**Why this priority**: the copy exists already; without the guide nobody finds it.

**Independent Test**: follow the guide's command with the kept copy; the restored song has the versions of the song before the upgrade.

**Acceptance Scenarios**:

1. **Given** the guide, **When** the person looks for an upgraded song, **Then** they find the older program's command, the studio's menu entry, the
   place of the copy, and that changes made after the upgrade are not in it.

### Edge Cases

- The song file is old and damaged: it is refused as today, without the question. Nothing is upgraded.
- Another program holds the song: it is refused as today, without the question, because nothing would be upgraded.
- The song's folder has an empty song file: it is a new song; no question.
- The check of the song file can't run: the song isn't upgraded, as today.
- A window that asks no questions (the start test `--smoke-test`): the older song isn't opened, and the status line says why.
- The person cancels while the file is checked: no question comes; nothing is changed, as today.
- The program is killed while the question is shown: the song file is unchanged.
- A song is made new from a backup or an archive of version 11: the new song has version 12 and the source is unchanged. No question, because no
  existing song is upgraded.
- Another program (not MidiGenesis, which the song's lock keeps out) replaces or removes the song file while the question is open: the studio
  doesn't notice it. Don't open touches nothing. Upgrade and open counts for the file that is there now. An older file is copied and then
  upgraded; a file of the present version opens without a copy; a file of a newer version is refused. An older file with a broken structure is
  refused when its copy is checked; other damage is found by the check after the upgrade, and the song then opens read-only. If the file is
  gone, a new empty song is made in its place.
- The older program crashed and left its journal beside the song file, the person answers Upgrade and open, and the copy can't be made: the song
  isn't upgraded and isn't opened, but closing the file can write the journal into it. Its bytes can then differ; the music and the version
  don't. The last sentence of W1 is about Don't open, which leaves every byte of the song file as it is in this case too.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before the studio upgrades an existing song file, it MUST ask the person, whichever way the song is opened.
- **FR-002**: The question MUST say what happens, that older versions can't open the song afterwards, and the folder of the copy (W1).
- **FR-003**: The question MUST offer exactly two answers, Upgrade and open, and Don't open. Don't open MUST be the default and the answer of Esc and of
  closing the question.
- **FR-004**: Until the person has answered Upgrade and open, the song file MUST keep its bytes and no copy MUST be made. No list, preview, check or
  backup of the studio MUST upgrade a song file.
- **FR-005**: After Don't open, the studio MUST keep the song that was in the window, and MUST say that the older song wasn't opened and wasn't
  changed (W2, W3), also after a start with that song.
- **FR-006**: The question MUST come after the question about unsaved changes and after the read-only check of the song file. It
  MUST NOT come for a song of the present version, a new or empty song, a damaged older song, or a song that another program holds.
- **FR-007**: When nobody can be asked, the studio MUST NOT upgrade the song, and MUST say why it wasn't opened (W4).
- **FR-008**: A command of `midigenesis_ws` or the start of `midigenesis_ws_mcp` that upgraded a song MUST write one line to the error output with the old and the new
  version and the full path of the copy (W5). The output, the exit codes and the behaviour MUST stay as they are.
- **FR-009**: The guide MUST describe both ways back and what the copy doesn't hold (W6).
- **FR-010**: The upgrade itself, the copy and the order of the two MUST stay as they are; when the copy can't be made, there is no upgrade.

### Owner texts (exact; not approved yet)

- **W1**, the question of the studio. Title: "Upgrade this song?". Text: "This song was saved by an older version of MidiGenesis." Below it:

  > To open it here, its song file has to be upgraded. After that, older versions of MidiGenesis can't open this song any more.
  >
  > Before the upgrade, a copy of the song file as it is now is kept in this folder:
  > `<song folder>\migration-backups`
  >
  > If you don't open it, the song file stays exactly as it is.

  Buttons: "Upgrade and open", "Don't open" (default).
- **W2**, the status line of the window after Don't open (it exists already for Cancel): "Opening the song workspace was cancelled; nothing was changed."
- **W3**, the start screen after Don't open: "The song was not opened. Its song file was not changed."
- **W4**, a window that asks no questions: "This song was saved by an older version of MidiGenesis and has to be upgraded before it can be opened. This
  window can't ask you, so the song was not opened. Its song file was not changed."
- **W5**, the command line, one line: "note: this song's file was upgraded from version `<old>` to version `<new>`; older versions of MidiGenesis can't open it any
  more. A copy from before the upgrade is in `<folder of the copy>`"
- **W6**, the section "An older version of MidiGenesis doesn't open my song any more" in `docs/guides/troubleshooting.md`.

### Key Entities

- **Song file**: the one file that holds a song, with its version number.
- **Copy from before the upgrade**: a folder below the song's `migration-backups`, named after both versions and the time, with the old song file and its
  description. The program never removes it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the studio's ways to open a song folder, a song of version 10 or 11 is upgraded only after the answer Upgrade and open.
- **SC-002**: After Don't open, Esc and closing the question, the SHA-256 of the song file is the same as before in every case, and no new copy is in the
  song's folder `migration-backups`. Copies from earlier upgrades stay there unchanged.
- **SC-003**: A song of the present version and a new song open with 0 questions.
- **SC-004**: The output and the exit code of a command on an older song are the same as before this feature; the error output has exactly 1 line more.
- **SC-005**: With the code before this feature, the tests of FR-001 and FR-008 fail.

## Assumptions

- The person can open the song file's folder; the studio shows its full path in the question.
- The present check before every opening is read-only and stays so. The lock file and the database's own journal files in the song's folder can appear
  with any opening; "unchanged" means the song file and `migration-backups`.
- Songs that are upgraded already are not looked at. Opening an older song without upgrading it (read-only) is not part of this feature, because
  the program can't show an older file.
- Songs in the old single-file form (`.mgproj`, `.txt`) have no upgrade of this kind; File > Open takes only those.
- No provider is contacted.
