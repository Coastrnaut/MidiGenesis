# Feature Specification: Opening never creates a song

**Feature Branch**: `feat/mg-4856-opening-is-safe` (ledger id MG-4856, spec folder `specs/4856-mg-4856-opening-never-creates`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4856, the lead's brief of 2026-12-25 (ruling 298); research SWEEP-Z, finding Z-1.

## Background (facts before this feature)

- A song is a folder with a song file (`workspace.sqlite`) in it.
- The start screen checks only that the folder of a recent song exists. When the song file is not in it, the studio makes a new, empty
  song there. The same happens when the studio starts with `--workspace`.
- A synchronised folder (OneDrive, Dropbox) can exist before its song file has arrived. The person then sees an empty song, and the
  synchronising program can later put the empty file in place of the real one, or keep both.
- The commands of `midigenesis_ws` already refuse a folder without a song file. The tool server `midigenesis_ws_mcp` with write rights made a
  song. An empty or half-made song file was filled with a new song by every program.

## What this replaces

Amendment 001 of MG-4049 says that an empty song file "opens writable" as a new song, and tested it as
`backlog.mg4049.ac05_empty_file_opens`. Ruling 298 replaces that rule: an empty song file is refused. The spec folder of MG-4049 stays as it
is; its test of an empty file now expects the refusal and is called `backlog.mg4049.ac05_empty_file_refused`. The rule of MG-4049 that a new, empty *folder* becomes a song stays for New Song only.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: Which ways may make a song? → A: In the studio, New Song in all its forms (the start screen's page, quick start, a new AI song) and the
  imports. On the command line, `create` and the commands that import into a new folder. All others open.
- Q: What about a folder that does not exist? → A: Refused with a text of its own; the folder is not made.
- Q: May the check read a song file whose newest changes are still in its journal? → A: Yes, but it must not write beside the song. When it
  can't tell for sure, it lets the open go on, which has its own checks.
- Q: What of a song file that another program holds, or that is only online? → A: Not "missing". MG-4859 names it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song that has not arrived yet stays safe (Priority: P1)

A person starts the studio on a second computer. The song's folder is there, its file is still on the way. They choose the song from the
recent songs. The studio says that the song file isn't in the folder yet, and leaves the folder alone. Later they choose it again and it
opens.

**Why this priority**: today the person can lose their song to an empty one.

**Independent Test**: choose a recent song whose folder has no song file; compare the folder before and after.

**Acceptance Scenarios**:

1. **Given** a folder that is empty, holds only the song's journal, or holds the song file under another name, **When** the person opens it
   from the recent songs or starts the studio with `--workspace`, **Then** the studio says "The song file isn't in this folder (yet). If the
   folder is synchronised, wait until it is complete.", no song is open, and the folder has the same files with the same bytes.
2. **Given** a folder that does not exist, **When** the studio starts with it, **Then** it says "This song folder does not exist. Nothing was
   created." and makes no folder.
3. **Given** scenario 1, **When** the song file has arrived and the person opens the song again in the same window, **Then** it opens with its
   notes.

---

### User Story 2 - An empty or half-made song file is left alone (Priority: P1)

The song file is there but holds no finished song: it has 0 bytes, or making the song was interrupted.

**Why this priority**: a synchronising program can put an empty placeholder where the real file will be.

**Independent Test**: open five kinds of such files; compare the bytes.

**Acceptance Scenarios**:

1. **Given** a song file of 0 bytes (with or without a journal), a database without tables, or tables without a song (also after a crash),
   **When** it is opened from the recent songs or with `--workspace`, **Then** the studio says that the file holds no finished song and that
   nothing was changed, and the folder is byte for byte the same.
2. **Given** a finished song whose newest changes are still in its journal after a crash, **When** it is opened, **Then** it opens with those
   changes.

---

### User Story 3 - Commands and the tool server keep the same rule (Priority: P2)

A person runs a command, or lets an AI's tool server start, on a song's folder that is still being synchronised. The program ends with an
error that names the reason, and they run it again when the song file is there.

**Why this priority**: they are used by scripts and by an AI, where nobody sees an empty song appear.

**Independent Test**: run four programs on three kinds of folders without a song.

**Acceptance Scenarios**:

1. **Given** an empty folder, a folder with only a journal, or an empty song file, **When** `midigenesis_ws compose`,
   `midigenesis_studio_core studio info` or `midigenesis_ws_mcp` (with or without write rights) opens it, **Then** the program ends with an
   error and the folder is unchanged.
2. **Given** `midigenesis_ws create`, **When** it runs on a new folder, **Then** it makes a song, and the tool server opens it.

---

### User Story 4 - New Song still makes a song (Priority: P1)

A person chooses New Song, gives it a name and a place, and gets an open, empty song that they can write in.

**Why this priority**: the new rule must not stop the one way that should create.

**Independent Test**: make a song through New Song's way.

**Acceptance Scenarios**:

1. **Given** a folder that does not exist, **When** the person makes a new song in it, **Then** the song is there, open and writable.

### Edge Cases

- The song file disappears between the check and the open: the studio looks a second time after it has the song's lock and refuses. The lock
  file can then stay in the folder.
- The person has unsaved changes in another song: the refusal comes before the question about them, so nobody discards work for a song that
  can't be opened.
- Reading a file that is only online takes long: the window goes on painting and offers Cancel.
- Another program's database under the song's name: refused as holding no finished song.
- A large file (over 8 MB together with its journal) that can't be read without writing: it is taken for a song, and the open's own checks
  decide. When it holds no song after all, the open stops and makes none.
- A new AI song that was stored but whose file is gone when the window opens it: refused with the same text; nothing is made.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every way to open a song that is not New Song or an import MUST refuse a folder that does not exist, one without a song file, and
  one whose song file holds no finished song. One exception: a file of more than 8 MB together with a journal that isn't empty is not looked
  into (Edge Cases). The open that follows MUST then stop without making a song; it may bring the journal into the file.
- **FR-002**: A refusal MUST create, change and remove nothing in the folder: no song file, no lock file, no journal file. One
  exception: a song file that disappears after the check (Edge Cases) can leave the lock file.
- **FR-003**: The three refusals MUST each have their own text. The studio and `midigenesis_ws_mcp` with write rights use the texts and codes
  of New wording. The writing commands of `midigenesis_ws` and the `studio` commands keep `ws.cli.not_found` for a missing folder and
  `ws.cli.not_workspace` for a folder without the song file, with their own texts, and give an unfinished song file as `ws.cli.not_workspace`
  with the text of `ws.open.unfinished` (contracts/ways-to-a-song.md).
- **FR-004**: New Song, `midigenesis_ws create` and the imports MUST make songs as before.
- **FR-005**: A finished song MUST never be refused by this check, also when its newest changes are only in its journal.
- **FR-006**: The studio MUST refuse before it asks about unsaved changes, and its window MUST go on painting while it looks.
- **FR-007**: The quickstart guide MUST say that opening never makes a song.

### Every way to a song

| Way | Kind |
|---|---|
| Start screen, recent song | opens |
| Studio started with `--workspace` | opens |
| New AI song, after it was stored | opens |
| Start screen's New Song page, quick start | creates |
| "Save as song" of a stored AI result, imports in the studio | creates |
| `midigenesis_ws create`, `import --into`, `restore --into` | creates |
| every other `midigenesis_ws` command that writes, `studio` commands | opens |
| `midigenesis_ws_mcp`, with and without write rights | opens |

### Key Entities

- **Finished song**: a song file with a song record in it.

## New wording (defaults, for the owner's list)

- `ws.open.no_song_file`: "The song file isn't in this folder (yet). If the folder is synchronised, wait until it is complete." (ruling 298)
- `ws.open.no_folder`: "This song folder does not exist. Nothing was created."
- `ws.open.unfinished`: "The song file in this folder holds no finished song: it is empty, or making it was interrupted. Nothing was changed. If
  the folder is synchronised, wait until it is complete."
- Quickstart: "Opening never makes a song. If the song file isn't in the folder (a synchronised folder may still be waiting for it), the studio
  says so and leaves the folder as it is."

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all tested folders without a finished song (9 kinds in the studio, a missing folder among them, 3 for the commands and the tool server), 0 files are
  created, changed or removed.
- **SC-002**: A song that arrives later opens at the next try with 100% of its tracks.
- **SC-003**: Each planted fault of quickstart.md turns its named tests red.

## Assumptions

- The person or their synchronising program brings the song file; the studio doesn't watch the folder.
- Conflict copies of two computers are MG-4857, recognising song folders is MG-4827, a damaged song file is MG-4049.
- No real OneDrive folder was tried; the tests plant the files that such a folder shows.
