# Feature Specification: A song that did not close normally is asked about from every door

**Feature Branch**: `feat/mg-4350-recovery-every-door`
**Created**: 2026-12-23
**Status**: Draft
**Input**: MG-4350 (lost work), C:/GIT/MidiGenesis-tmp/alloc-after-q.md: "reopen-after-a-crash-from-every-door". The
recovery question of MG-346 (Recover, Open read-only, Export, with the last approved take of MG-3816) and the steps the
window takes after it opens a song (the unsaved plan text, the saved composer session with its paid open proposals,
autosave, the recovery summary, the storage warning, backups) happen today only for a song given with `--workspace` at
start. The start screen, the quick start and the new AI song miss some or all of them. Second part: closing on a draft
branch gives a false "did not close normally" at the next open, and the plan text kept there is not offered.

## Clarifications

### Session 2026-12-23

Autonomous run: each answer is the recommended default, recorded as a reversible lead-side decision (CLAUDE.md: never
stop to ask).

- Q: After a normal close on a draft branch, should the next open record that close for the branch it opens, or open the
  song on the branch that was last active? → A: Open the song on the branch the studio window last showed: its close
  record and its plan text are then read where they were left. Amended on the lead's review (2026-12-23): checkpoints
  cannot decide this, because the studio window is not their only writer (the workspace command `checkpoint.create`,
  src/workspace/commands.cpp:173-178, used by the CLI and MCP; src/workspace/plan_bridge.cpp:213;
  src/composer/quickstart.cpp:312), so a song could open on an AI's draft the person never looked at. Only the branch
  the window itself last showed counts, else main. A damaged song still opens on the newest intact version of main
  (MG-4049), unchanged.
- Q: Is a song opened into a window that already shows a song a door of this feature? → A: Amended after the red run
  (2026-12-23, C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/4350/red.log): not today. The window refuses it before any scan
  (`doc.ws.attached`: "a workspace is already attached", StudioDocument::attachImpl), so nothing is opened or written
  and no question is due. Opening another song from a window that shows one belongs to MG-4349 (its question about the
  song in the window); once that path opens a second song, it goes through the same attach and is asked the same way.
- Q: Is the question asked in a window made without the question on (the smoke test, tests that do not turn it on)? →
  A: No: as MG-346 decided, such a window recovers without asking (Recover only records recovery marks); the window
  the program starts (outside the smoke test) always has it on, whichever door is used later.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The question comes however the song is opened (Priority: P1)

The person's studio stopped (a crash, a power cut) while a song was open. Later they open that song again, from the start
screen's recent songs rather than by starting the studio with the song. Today the studio recovers it without asking and
writes its recovery marks; the person never sees what happened or the choice to look at it read-only or export it first.

**Why this priority**: the question exists to protect work after a stop; a door that skips it takes the choice away and
writes into the song before the person decides.

**Independent Test**: make a song whose session stopped without closing, start the window without a song, open the song
the way the start screen's recent list does, and answer the question with Open read-only.

**Acceptance Scenarios**:

1. **Given** a song whose last session did not close normally, **When** the person opens it from the start screen's recent
   songs, **Then** the same recovery question is asked once as at a start with the song, with the same choices and the
   last approved take.
2. **Given** that question, **When** the person chooses Open read-only (or presses Escape or closes the question),
   **Then** the song opens read-only, its song file is unchanged, and the same question comes again at the next open.
3. **Given** that question, **When** the person chooses Recover, **Then** the song opens writable with its stored
   versions, drafts and open proposals, as after a start with the song.
4. **Given** a song started with `--workspace`, **When** it opens, **Then** the question is asked as today (no change).

---

### User Story 2 - A new song gets the same care as an opened one (Priority: P2)

The person makes a new song with the quick start or the new AI song window. Today the window's after-open steps do not run
for it: no backups are scheduled, no storage warning is shown, the save badge and autosave pause are not set.

**Why this priority**: backups and the storage warning protect the work made from then on.

**Independent Test**: make a new song the way the New Song ways do, in a window started without a song, and read the
backup status and the status line.

**Acceptance Scenarios**:

1. **Given** a window with no song, **When** a New Song way makes and attaches a new song folder, **Then** backups are
   scheduled for it, the storage warning is shown when it applies, and the autosave pause and save badge are set, as when
   a song is opened.
2. **Given** a new song, **When** it is attached, **Then** no recovery question is asked (nothing to recover).

---

### User Story 3 - Closing on a draft branch is a normal close (Priority: P2)

The person works on a draft branch and closes the studio normally. Today the close is recorded on the draft, so the next
open of the song says the last session did not close normally, and the plan text the person left on the draft is not
offered.

**Why this priority**: a false alarm teaches people to ignore the question; the plan text is unsaved work.

**Independent Test**: open a song, switch to a draft branch, leave plan text there, close the window normally, open the
song again.

**Acceptance Scenarios**:

1. **Given** a normal close while a draft branch was active, **When** the song is opened again, **Then** no recovery
   question is asked.
2. **Given** plan text left unsaved on that draft branch, **When** the song is opened again, **Then** the song opens on
   that branch (the one the window last showed) and the plan text is in the plan editor; the status names the branch
   and how to get back to main.
3. **Given** a song closed normally on main, **When** a checkpoint is written on another branch from outside the window
   (a command, the MCP server, an autonomous run), even a newer one, **Then** the song opens on main without a question.

### Edge Cases

- The person cancels the open during the check (MG-4049) or answers MG-4349's question about the unsaved song in the
  window with Cancel: nothing is opened, nothing is written, and the recovery question is not asked (it belongs to the
  open that did not happen).
- Another instance holds the song (MG-325): it opens read-only without the question, as today.
- The song file is damaged (MG-4049): it opens read-only with the damage notice, without the recovery question, as today.
- Export is chosen and the person cancels the file dialog: the song opens read-only, nothing is written (as today).
- Two doors at once (a recent song while another open runs): the second is refused `doc.open.busy` (MG-4049).
- Not doors for song folders today, out of scope and never counted as passing: File > Open (it takes `.mgproj` files and
  song texts), dropping a folder on the window, a double click on a folder (the program reads only `--workspace`), a
  second window in one program, and a second song in a window that already shows one (refused `doc.ws.attached` today;
  MG-4349's path). If one of them is added later, it opens through the same place and is asked the same way.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every way a song folder enters the studio window (a start with the song, the start screen's recent songs,
  the quick start, the new AI song window) MUST go through one place that asks the recovery question and takes the
  window's after-open steps.
- **FR-002**: The recovery question MUST be the one of MG-346 (Recover, Open read-only, Export; the reasons and the last
  approved take of MG-3816), asked once per open, before anything is written for the new session, in every window that
  has the question on (the window the program starts, outside the smoke test), whichever door is used.
- **FR-003**: Open read-only, Escape and closing the question MUST open the song read-only and write nothing; the same
  question MUST come again at the next open. No answer blocks opening: every choice opens the song or, for Export with a
  file, writes the copy and then opens read-only.
- **FR-004**: The window's after-open steps (the unsaved plan text, the saved composer session with its open proposals,
  the autosave pause, the recovery summary, the storage warning, backups, the save badge) MUST run once after every
  successful attach, whichever door it came from.
- **FR-005**: A song MUST open on the branch the studio window last showed (when it still exists and is not archived),
  else on main, so that a normal close is read as a normal close whichever branch was active at the close. Checkpoints
  written from outside the window never choose the branch. A damaged song keeps MG-4049's rule (the newest intact
  version of main).
- **FR-006**: Plan text left unsaved on the branch the window last showed MUST be in the plan editor at the next open,
  after a normal close and after Recover alike, and the status MUST name that branch, and how to get back to main, when
  it is not main.
- **FR-007**: The order with MG-4349 MUST be: first its question about the unsaved song in the window, then the open with
  the recovery question; a Cancel in either opens nothing and writes nothing.
- **FR-008**: The acceptance tests MUST go the person's way: the studio window offscreen with the question on, song folders
  made by the test, a stop made without the close sequence; one planted fault per acceptance part.

### Key Entities

- **Door**: a way a song folder enters the window (start with the song, recent song, quick start, new AI song).
- **Recovery question**: the MG-346 choice for a song whose last session did not close normally.
- **Close record**: what a normal close leaves so the next open knows the session ended normally.
- **Shown branch**: the branch the studio window last showed, remembered in the song by the window only.

## Success Criteria *(mandatory)*

- **SC-001**: For a song whose session stopped, 2 of 2 doors that open an existing song (start with the song, recent
  song) ask the recovery question exactly once.
- **SC-002**: After Open read-only (and after Escape), the song file is byte-identical in 2 of 2 tries, and the question
  is asked again at the next open.
- **SC-003**: 2 of 2 New Song ways leave the new song with backups scheduled and the after-open steps taken.
- **SC-004**: After a normal close on a draft branch, 0 recovery questions at the next open, and the plan text left there
  is offered in 1 of 1 tries; a newer checkpoint written from outside the window on another branch leaves the song on
  main in 1 of 1 tries.
- **SC-005**: Each planted fault (the question not installed for every door, the after-open steps skipped for a New Song
  way, the close recorded only on the active branch) makes at least one acceptance test fail.

## Assumptions

- "Not now" in the lead's words is Open read-only (and Escape or closing the question): it writes nothing and keeps the
  song as it is, so the question comes again.
- The New Song ways make new, empty folders, so their recovery scan is clean; they need the after-open steps, not the
  question.
- MG-4355 (the kept legacy recovery journal `recovery-2.mgj` never offered) is a different question (the autosave journal
  of the legacy document, offered at start), so it is not part of this feature.
- The question's texts and buttons stay as MG-346, MG-1632 and MG-3816 made them.
- Offline: nothing is sent; no provider is contacted by any door; locks and stale revisions are refused as today; the
  core stays Qt-free.
