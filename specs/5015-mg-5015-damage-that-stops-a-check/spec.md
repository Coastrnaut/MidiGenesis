# Feature Specification: Damage that stops a check is named, and a stopped change can be put right

**Feature Branch**: `feat/mg-4856-opening-is-safe` (ledger id MG-5015, spec folder `specs/5015-mg-5015-damage-that-stops-a-check`)

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5015, the lead's brief of 2026-12-26; research RECHECK/MG-4909-b, finding S1.

## State on main (2026-12-31)

- Story 1 is brought over from the old branch and fitted to today's main. MG-4909 on main keeps the findings for a song of an older format; for a song of
  the current format the fault was still there: `integrityProblems()` ended with an error at the first check that damage stopped.
- **Story 2 waits for the owner** (its two sentences, and that the studio takes a stopped change back without a question). None of its code is
  brought: FR-003, FR-004, FR-005, the part of FR-006 about it, SC-003, SC-004 and tasks T008 to T012 are open. Its code stands on
  feat/mg-4856-opening-is-safe (0354a3a8bd, fafcd08967). Until then such a song is answered as before.
  If the owner hasn't answered when this branch joins, Story 2 becomes a feature of its own (slug interrupted-change-taken-back), and the open
  requirements, criteria and tasks named here go with it.
- The ledger's acceptance (AC-1) is Story 1 alone.

## Background (facts before this feature)

- `health`, `validate` and the studio make several checks of a song. When damage stops one of them in a song of the current format, the whole
  check ended with an error. The findings made before it were lost, and `health` said that the state is unknown.
- MG-4909 repaired this for songs of an older format only.
- Backup, restore and the check before a write use the same check. For them an error is right: they refuse.
- A program can be stopped in the few milliseconds in which it changes the song file with a rollback journal. The song is whole, but the
  stopped change must be taken back first, and only a program that writes can do that.
- Until then every program that opens the song only for reading failed and said "Close other programs that use the song", which never helps. The studio
  looks at a song by reading first, so it couldn't open such a song at all.

## Clarifications

### Session 2026-12-26

Autonomous run: each question is answered with a documented default (reversible).

- Q: Do backup, restore and the check before a write change? → A: No. They keep the strict check and refuse with the same code as before.
- Q: Does a reading command take the stopped change back? → A: No. Reading commands change nothing. They say what helps.
- Q: May the studio take it back without a question? → A: Yes. Opening a song for editing always did that before the check by reading came first;
  the change was never finished, so nothing that was saved is lost. The studio does it only while it holds the song's lock.
- Q: Which exit code has the answer about a stopped change? → A: 7 (refused). The song isn't damaged (5), and the file can be read (3).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - All damage is named (Priority: P1)

A person checks a damaged song. One damaged place stops one of the checks. The answer still names this place and everything else that was found, and says
that the song is damaged.

**Why this priority**: "unknown" makes the person look for other programs instead of a backup.

**Independent Test**: destroy a table's first page in one song and remove a table in another; run `health` and `validate`.

**Acceptance Scenarios**:

1. **Given** a song of the current format with a destroyed page that stops the check of links, **When** the person runs `health` or `validate`, **Then** the
   answer names the findings of the file check and "foreign_key_check: could not be finished (ws.store.corrupt)", and ends with exit code 5.
2. **Given** a song in which a table is missing, **When** they run the same, **Then** the answer names the record that could not be read, with exit
   code 5, and `health --json` says "problems", not "unknown".
3. **Given** either song, **When** the person makes a backup, **Then** it is refused and no copy is left.
4. **Given** either song, **When** a program asks for the check before a write, **Then** it refuses with `ws.health.integrity_unknown`, as before.
5. **Given** a backup whose check is stopped by damage, **When** the person restores it, **Then** the restore ends with the error of the check and
   makes no folder, as before.

---

### User Story 2 - A song left in a stopped change can be used again (Priority: P1)

A program was killed while it changed the song file. The person looks at the song with a reading command and is told what puts it in order. Or they
open it in the studio, and it opens.

**Why this priority**: the song is healthy, and nothing that the program advised made it readable.

**Independent Test**: leave a song file with the journal of an unfinished change; run five reading commands, then `backup`; open the same in the
studio.

**Acceptance Scenarios**:

1. **Given** such a song of the current or an older format, **When** the person runs `health`, `validate`, `info`, `history` or `export`, **Then** the answer
   is `ws.open.stopped_change` with the way out, exit code 7, no word of damage, and nothing in the folder changes.
2. **Given** this answer, **When** the person runs `backup`, **Then** it succeeds, and afterwards `health`, `validate` and `export` succeed.
3. **Given** such a song, **When** the person opens it in the studio, **Then** it opens for editing without a damage notice, and every version from before
   holds the same music.

### Edge Cases

- Damage and a stopped change together: the stopped change is taken back, then the check names the damage.
- The person cancels the opening in the studio during the first check: the stopped change is not taken back.
- The song is open in another window, or the person opens it only for reading: the studio has no lock, changes nothing, and says that the song must
  be open for editing and nowhere else.
- The song lies in a folder in which no file can be changed: the stopped change can't be taken back; the studio shows the error. MG-4860 covers
  such folders.
- The song is busy or can't be read because of a fault of the drive: still "could not be checked", as MG-4909 made it.
- The table of the stored objects is missing or not complete: "the stored objects could not be read (ws.store.corrupt)".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For a song of the current format, `health`, `validate` and the studio MUST name damage that stops a check as a finding, together with every
  other finding.
- **FR-002**: `backup`, `restore` and the check before a write MUST refuse such a song with the same codes as before.
- **FR-003**: A reading command MUST answer a stopped change with `ws.open.stopped_change`, the advice that helps and exit code 7. It MUST NOT speak of
  damage or other programs, and MUST change nothing in the folder.
- **FR-004**: When the studio opens such a song for editing, it MUST take the stopped change back while it holds the song's lock, then check the song,
  then open it.
- **FR-005**: Commands that write MUST take the stopped change back, as before.
- **FR-006**: The command line guide MUST describe both answers. Accepted when its section on `health` and `validate` does.

### Key Entities

- **Finding**: one damaged place, in the words of `validate`.
- **Stopped change**: a change of the song file that a program began and didn't finish; its journal still lies beside the file.

## New wording (defaults, for the owner's list)

- "The song can't be read yet: a program was stopped while it changed the song file, and that change must be taken back first. Nothing was changed. Open
  the song in the studio, or run a command that writes to it, for example midigenesis_ws backup DIR; either puts the file in order."
- Studio, without the lock: "The song can't be read yet: a program was stopped while it changed the song file, and that change can be taken back only
  when the song is open for editing and nowhere else. Nothing was changed. Close other windows and programs that use the song, then open it again
  for editing."
- "the stored objects could not be read (ws.store.corrupt)"
- "the stopped change could not be taken back: REASON"

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 2 of 2 kinds of damage that stop a check, `health` and `validate` name the damaged place and say "damaged", never "unknown".
- **SC-002**: Backup, restore and the check before a write refuse in 100% of the tested cases, with unchanged codes, and leave no copy.
- **SC-003**: 5 of 5 reading commands give the advice for a stopped change in both formats and change 0 files; after one writing command all succeed.
- **SC-004**: The studio opens such a song at the first try, and every earlier version has the same music.
- **SC-005**: Each planted fault of quickstart.md turns its named tests red.

## Assumptions

- That a stop of this product really leaves such a journal wasn't tried; the tests make one with a second connection to the song file.
- The checks of the history and the AI exchange log are not part of this feature.
