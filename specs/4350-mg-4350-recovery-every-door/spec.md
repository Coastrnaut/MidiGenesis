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
  record and its plan text are then read where they were left. Amended on the lead's review (2026-12-23): the newest saved
  state of the song cannot decide this, because commands and AI assistants save states too (research.md R4), so a song
  could open on an AI's draft the person never looked at. Only the branch the window itself last showed counts, else
  main. A damaged song still opens on the newest intact version of main (MG-4049), unchanged.
- Q: Is a song opened into a window that already shows a song a door of this feature? → A: Amended after the red run
  (2026-12-23): not today. The window refuses it before the song is looked at ("a workspace is already attached"), so
  nothing is opened or written and no question is due. Opening another song from a window that shows one belongs to
  MG-4349 (its question about the song in the window); once that path opens a second song, it goes through the same attach and is asked the same way.
- Q: Is the question asked in a window made without the question on (the smoke test, tests that do not turn it on)? →
  A: No: as MG-346 decided, such a window recovers without asking (Recover only records recovery marks); the window
  the program starts (outside the smoke test) always has it on, whichever door is used later.

### Session 2026-12-23, after the independent reading (reader CC)

- Q: The song opens on the draft that was last shown. How is a crash noticed there, when nothing but notes was stored on
  it? → A: Every branch the window shows gets the same start mark as the branch a song opens on, before the branch is
  remembered. A stop without a close is then noticed on any branch.
- Q: What does Export do when the chosen file exists (the person said "replace" in the system's own question) or can't be
  written? → A: Nothing is overwritten (MG-346 stays), the song opens read-only as after any Export, and the window says
  that nothing was exported and why. Before, the song was not opened at all.
- Q: A song that a studio of before this feature last closed on a draft: the branch isn't remembered yet, so main is read
  and the question is false. Can that be avoided safely? → A: Yes. When no branch is remembered, main has no close at its
  end, and the newest record of the whole song is a close that carries the window's own drafts on another branch, then
  the window last showed that branch, and the song opens there. Close records without those drafts (Run controls,
  commands) are never used for this. The branch is then remembered at the first writable open, so this is decided once per
  song. What remains: a command that writes a close record together with a copy of the window's own drafts, after a real
  crash of an old studio, would hide that one crash.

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
5. **Given** that question, **When** the person chooses Export and picks a file that exists (and says "replace"), or a
   place that can't be written, **Then** that file is unchanged, the song opens read-only, and the window says that
   nothing was exported and why.

---

### User Story 2 - A new song gets the same care as an opened one (Priority: P2)

The person makes a new song with the quick start or the new AI song window. Today the window's after-open steps do not run
for it: no backups are scheduled, no storage warning is shown, the save badge and autosave pause are not set.

**Why this priority**: backups and the storage warning protect the work made from then on.

**Independent Test**: make a new song with the quick start's own buttons and with the AI song's own buttons, in a window
started without a song, and read the backup status and the save badge.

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
4. **Given** the person switched to a draft branch, changed only notes there and the studio stopped without a close,
   **When** the song is opened again, **Then** the recovery question is asked once and the song opens on that draft with
   those notes. The same holds for a branch that was closed normally in an earlier session.
5. **Given** plan text typed on a draft branch before such a stop, **When** the person chooses Recover, **Then** the plan
   text is in the plan editor, and the status names the branch.
6. **Given** a normal close, **When** a version is stored on the same branch from outside the window, **Then** the question
   is asked once at the next open, one of its reasons says that versions were stored after the last normal close, and
   after Recover that version is shown.
7. **Given** a song that a studio of before this feature closed normally on a draft branch, **When** it is opened for the
   first time after the update, **Then** no question is asked and the song opens on that draft with its plan text.

### Edge Cases

- The person cancels the open during the check (MG-4049) or answers MG-4349's question about the unsaved song in the
  window with Cancel: nothing is opened, nothing is written, and the recovery question is not asked (it belongs to the
  open that did not happen).
- Another instance holds the song (MG-325): it opens read-only without the question, as today.
- The song file is damaged (MG-4049): it opens read-only with the damage notice, without the recovery question, as today.
- Export is chosen and the person cancels the file dialog: the song opens read-only, nothing is written (as today).
- Export is chosen and nothing can be written (the file exists, the disk is full, the folder is gone): the song opens
  read-only and the window says why nothing was exported (US1 scenario 5).
- The first open after the update of a song last closed on a draft: no question (US3 scenario 7). An old song that really
  stopped is still asked about, also when a command or Run controls closed another branch later.
- A version stored on the same branch from outside after a normal close: the question comes (US3 scenario 6). Its first
  sentence still says that the last session did not close normally, which isn't true there; only the reason below it
  is right. The same holds for a request that waits for a decision. The words are MG-346's, so changing them is left to
  the lead (open).
- The branch can't be remembered (the song can't be written at that moment): the song opens on the branch remembered
  before, else on main. A remembered branch that was archived: the song opens on main. In both cases the question can come
  although the close was normal. Nothing is lost.
- "Save and close" in Run controls writes a close record while the window stays open: MG-4405, not this feature.
- An edit that is refused at the close still leaves a normal close record: MG-4370, not this feature.
- The first backup of a new song is made when its folder is attached, before the brief is stored; the next one follows by
  the interval.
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
  question MUST come again at the next open. No answer blocks opening: every choice opens the song. Export with a new file
  writes the copy and then opens the song read-only. Export that can't write (the file exists, or writing fails) changes
  no file, opens the song read-only and MUST say that nothing was exported and why.
- **FR-004**: The window's after-open steps (the unsaved plan text, the saved composer session with its open proposals,
  the autosave pause, the recovery summary, the storage warning, backups, the save badge) MUST run once after every
  successful attach, whichever door it came from.
- **FR-005**: A song MUST open on the branch the studio window last showed (when it still exists and is not archived),
  else on main, so that a normal close is read as a normal close whichever branch was active at the close. When a song
  has no remembered branch yet (last used before this feature) and main has no close at its end, a close that carries the window's own drafts, newer than
  every other record of the song, names the branch the window last showed. No other record written from outside the window
  chooses the branch. A damaged song keeps MG-4049's rule (the newest intact version of main).
- **FR-006**: Plan text left unsaved on the branch the window last showed MUST be in the plan editor at the next open,
  after a normal close and after Recover alike, and the status MUST name that branch, and how to get back to main, when
  it is not main.
- **FR-007**: The order with MG-4349 MUST be: first its question about the unsaved song in the window, then the open with
  the recovery question. Cancel in MG-4349's question, or in the check while the song opens, opens nothing and writes nothing.
  The recovery question has no Cancel (FR-003).
- **FR-008**: The acceptance tests MUST go the person's way: the studio window offscreen with the question on, song folders
  made by the test, a stop made without the close sequence; one planted fault per acceptance part.

- **FR-009**: Every branch the window shows MUST get the start mark of the session when it is shown (at the open and at
  every branch change), before the branch is remembered, so that a stop without a close is noticed whichever branch was
  shown and whatever was stored on it. A read-only song gets no mark.
- **FR-010**: The user guide MUST say that a song opens on the branch last shown, how to get back to main, and what Export
  does when it can't write.

### Key Entities

- **Door**: a way a song folder enters the window (start with the song, recent song, quick start, new AI song).
- **Recovery question**: the MG-346 choice for a song whose last session did not close normally.
- **Close record**: what a normal close leaves so the next open knows the session ended normally.
- **Start mark**: what the window writes on a branch when it shows it; a start mark without a later close means the session
  stopped.
- **Shown branch**: the branch the studio window last showed, remembered in the song by the window only.

## Success Criteria *(mandatory)*

- **SC-001**: For a song whose session stopped, 2 of 2 doors that open an existing song (start with the song, recent
  song) ask the recovery question exactly once.
- **SC-002**: After Open read-only (and after Escape), the song file is byte-identical in 2 of 2 tries, and the question
  is asked again at the next open.
- **SC-003**: 2 of 2 New Song ways (the quick start, the AI song), each gone with its own buttons,
  leave the new song with backups scheduled and the after-open steps taken.
- **SC-004**: After a normal close on a draft branch, 0 recovery questions at the next open, and the plan text left there
  is offered in 1 of 1 tries; a newer checkpoint written from outside the window on another branch leaves the song on
  main in 1 of 1 tries.
- **SC-005**: Each planted fault listed in quickstart.md makes the acceptance test named beside it fail, and no other of
  this feature unless the list says so.
- **SC-006**: After a stop on a draft branch on which only notes were stored, the question comes in 1 of 1 tries, and in 1
  of 1 tries on a branch closed normally in an earlier session.
- **SC-007**: Export into an existing file and into a place that can't be written: 2 of 2 songs open read-only with the
  reason shown, 0 files changed.
- **SC-008**: First open after the update: 0 questions for a song closed normally on a draft, 1 question for a song that
  really stopped.

## Assumptions

- "Not now" in the lead's words is Open read-only (and Escape or closing the question): it writes nothing and keeps the
  song as it is, so the question comes again.
- The New Song ways make new, empty folders, so their recovery scan is clean; they need the after-open steps, not the
  question.
- MG-4355 (the kept legacy recovery journal `recovery-2.mgj` never offered) is a different question (the autosave journal
  of the legacy document, offered at start), so it is not part of this feature.
- The question's texts and buttons stay as MG-346, MG-1632 and MG-3816 made them.
- This feature builds on MG-346 (the question), MG-3816 (the last approved take in it), MG-325 (one writer per song),
  MG-4049 (the check at the open) and MG-4349 (the question about the song in the window). It changes one rule of MG-346:
  Export that can't write no longer ends the open (specs/346-mg-346-startup-recovery/amendments/001.md).
- Offline: nothing is sent; no provider is contacted by any door; locks and stale revisions are refused as today; the
  core stays Qt-free.
