# Feature Specification: A paid batch can be taken up again

**Feature Branch**: `feat/mg-4850-batch-window-close` (User Story 4, joins first), `feat/mg-4852-4850-factory-window` (the rest)

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "A paid song batch in the studio can be taken up again after Close, Stop, an uncertain song, an old approval or
a restart; a running batch whose window is closed goes on visibly and can be shown again; closing the studio asks."

## Background

The studio makes a batch of songs from one sentence: a plan, one approval, a pilot, then Release. Today the window can approve once and
its batch is lost when the window goes: after Close, after Stop, when a song has no certain outcome, and when the approval is older than
24 hours. The messages name commands that the window doesn't have. Close and Esc hide a running batch, which goes on sending, and nothing
shows it again. MG-4852 made Stop and Pause certain; this feature is about going on.

## Clarifications

### Session 2026-12-25 (defaults of the builder; reversible)

- Q: Does approving again also go on with the batch? → A: No. It records only; the person then presses Resume or Release (FR-006).
- Q: Does Resume end a Stop, and also a mark that another program set? → A: Yes, both, as the Run page does; a mark that stays is named (FR-005).
- Q: What does Close do with a batch that isn't running and isn't done? → A: The window hides; "Show the batch" stays, and the list opens it
  after a restart (FR-008).
- Q: What happens when a new batch is asked for while an unfinished one is hidden? → A: The new one takes its place as today; the earlier
  one stays in the list (FR-002). While one runs, a new one is refused as today.
- Q: What do Close, X and Esc do while songs are being made? → A: They ask (research's ruling 315, reversible): "Stop after the current
  song", "Keep going" or "Back"; Enter and Esc mean Back. Closing the studio asks the same without "Keep going" (FR-008, FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Go on with an earlier batch (Priority: P1)

A person paid for a pilot, closed the window or the studio, and comes back to release the rest.

**Why this priority**: The money for the pilot is spent, and the batch can't be finished today.

**Independent Test**: Finish a pilot, close, open the batch from the list, Release: only the unsent songs are sent.

**Acceptance Scenarios**:

1. **Given** a batch of 12 with a finished pilot and the studio started again, **When** the person opens it from the list of earlier
   batches, **Then** the window shows its plan and songs, nothing is sent, and Release is available.
2. **Given** that window, **When** the person presses Release, **Then** the 8 other songs are sent once each and the pilot songs are not.
3. **Given** a batch that was stopped, paused or ended early, **When** the person presses Resume, **Then** only songs never tried are sent.
4. **Given** a changed, missing or unreadable plan file of the batch, **When** the person opens it, **Then** nothing opens and nothing is
   sent, and the message names the file.
5. **Given** a planned batch, **When** the person uses the Run page or the command line on its folder, **Then** the file that describes the
   AI is there and fits the plan.

### User Story 2 - Approve again when the approval no longer holds (Priority: P1)

**Why this priority**: After 24 hours every batch is stuck today.

**Independent Test**: An approval of 25 hours ago: Resume sends nothing, Approve is available, after it Resume goes on.

**Acceptance Scenarios**:

1. **Given** an approval older than 24 hours, **When** the batch is opened or pauses for it, **Then** Approve is available and Release,
   Resume and Rerun send nothing.
2. **Given** that state, **When** the person approves again, **Then** the approval is recorded, still nothing is sent, and Release or
   Resume is available again.
3. **Given** an approval that can't be read, or was given for another program, another login or before a model change, **When** the batch
   is opened, **Then** it counts as no approval.

### User Story 3 - Make one song again (Priority: P2)

**Independent Test**: A song with no certain outcome: the question about a second charge comes first; No sends nothing, Yes sends one.

**Acceptance Scenarios**:

1. **Given** a chosen song that is uncertain, **When** the person presses Rerun song, **Then** the existing question about a second charge
   comes, preset to No; No, Enter and Esc send nothing; Yes sends this song once.
2. **Given** a chosen song that is held, failed or refused, or whose stored answer is gone, **When** the person presses Rerun song, **Then** this song alone is sent once.
3. **Given** a batch with uncertain songs, **When** it is opened, resumed or released, **Then** none of them is sent.

### User Story 4 - A running batch is never hidden (Priority: P1)

**Independent Test**: Close with songs under way, then Show the batch: the same window with Pause and Stop that work.

**Acceptance Scenarios**:

1. **Given** a running batch with 3 songs left and 8 under way, **When** the person presses Close, X or Esc, **Then** a question says that 3
   songs are not made yet and will go on being sent, and that 8 have already started and can still cost.
2. **Given** that question, **When** the person chooses "Stop after the current song", **Then** none of the 3 songs is started and the window
   closes; if the Stop can't be recorded, the window stays and says why.
3. **Given** that question, **When** the person presses Enter or Esc, however often, **Then** nothing changes: the window stays and the batch
   goes on.
4. **Given** that question, **When** the person chooses "Keep going", **Then** the window closes, and the main window shows "Show the batch",
   which brings the same window back, and "Stop the batch", which stops it.
5. **Given** a hidden batch, **When** its run ends, **Then** the studio says how, and "Show the batch" stays until the batch is shown or done.
6. **Given** a running batch, **When** the person closes the studio, **Then** the same question comes without "Keep going"; Enter and Esc keep
   the studio open and the batch running; "Stop after the current song" stops the batch, and the studio closes when the songs under way have
   ended.

### Edge Cases

- Another program is making the batch: it can be looked at, and nothing can be sent from this window until that ends.
- The batch is already open in the window: the list shows that window and opens no second one.
- A folder from before this feature has no file describing the AI: for Claude Code it is taken from the plan itself; a file that is there
  and doesn't fit the plan is refused.
- STOP or PAUSE was asked by another program: Resume clears both, as the Run page and `factory resume` do, or names the mark that stays.
- Every song has an outcome: the batch is done; Resume and Release are off, and songs can still be opened.
- Claude Code isn't connected or has another version: the batch opens, and the start is refused as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Planning a batch MUST keep, beside the song list, a file that describes the AI, readable by the Run page and the command line,
  and it MUST fit the plan's label.
- **FR-002**: The studio MUST list the batches of its own batch folder, newest first, with kind, number of songs, songs delivered and state,
  and open a chosen one in the batch window.
- **FR-003**: Opening MUST compare the plan, the song list and the AI description, and refuse with the file's name when one is missing,
  unreadable or different.
- **FR-004**: Opening, showing, closing and approving again MUST NOT send anything.
- **FR-005**: Resume MUST be offered after Pause, Stop and every early end while songs were never tried, and MUST send only those. It
  replaces the rule of MG-4852 that Resume doesn't end a Stop.
- **FR-006**: Approve MUST be offered again when the approval is missing, unreadable, older than 24 hours, or given for another program,
  login or model; until then no start may happen from the window. Approving again MUST only record.
- **FR-007**: Rerun song MUST be offered for a chosen held, failed, refused or uncertain song, and for one whose stored
  answer is missing or changed, and MUST make exactly one new attempt; for
  an uncertain song only after Yes to the existing question about a second charge.
- **FR-008**: Close, X and Esc during a run MUST ask as in User Story 4, with the number of songs not made yet and of songs already started;
  "Show the batch" MUST be visible while an unfinished batch window is hidden, and "Stop the batch" while its songs are being made. A Stop
  that was already asked is not asked about again.
- **FR-009**: Closing the studio during a run MUST ask as in User Story 4; Enter and Esc MUST change nothing.
- **FR-010**: Messages of the window MUST name its own buttons for going on, not commands.
- **FR-011**: A batch that another program is making MUST be shown without a way to send.
- **FR-012**: A changed song or plan MUST be refused as today.

### Key Entities

- **Batch folder**: the plan, the sentence, the song list, the description of the AI, the approval, the release and one record per attempt.
- **Batch state**: planned, waiting for release, running, paused, stopped, ended early, done; read from the folder, never guessed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After closing and starting again, 100% of the unsent songs of a batch can be sent, each once; no finished song is sent again.
- **SC-002**: In every scenario above, the number of songs sent equals the number the person asked for with that button.
- **SC-003**: A batch with an old approval goes on with two presses (Approve, then Resume or Release).
- **SC-004**: While a batch runs, there is no state of the studio in which neither its window nor "Show the batch" is visible.

## Assumptions

- The list is in the Tools menu; it reads only the studio's own batch folder.
- Approving again and going on are two presses, so an approval never sends by itself.
- New words about approval are a commit of their own and wait for the owner's yes; until then the window keeps today's words there.
- The Run page's own close question belongs to MG-4864, announcements in general to the finding AA-8.
