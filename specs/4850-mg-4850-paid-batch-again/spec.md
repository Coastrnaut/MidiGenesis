# Feature Specification: A paid batch can be taken up again

**Feature Branch**: `feat/mg-4852-4850-factory-window` (User Story 4 joins together with MG-4852; the rest follows separately)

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
- Q: What happens when a new batch is asked for while an unfinished one is hidden? → A: One that is being made,
  or waits for the person comes back into view, and the new one isn't planned; the person goes on there or presses Stop, and a stopped
  or done batch gives way. Its folder stays in the list (FR-002, FR-008).
- Q: What do Close, X and Esc do while songs are being made? → A: They ask (research's ruling 315, reversible): "Stop after the current
  song", "Keep going" or "Back"; Enter and Esc mean Back. Closing the studio asks the same without "Keep going" (FR-008, FR-009).
- Q: What does the question say when the number of songs left can't be read? → A: That it can't be read, with the reason's code, and that
  songs may go on being sent; it never says that none is left (FR-013).
- Q: Does a batch of the Run page fall under the same rules? → A: Yes (ruling 319, reversible): the same question with Back preset, the same two
  status bar buttons while its page isn't in sight, and closing the studio asks about it too, wherever its panel is (FR-014).
- Q: What happens when Windows ends the session? → A: Every running batch is paused, not stopped, at once and without a question (ruling 325,
  reversible); songs under way may end without a certain outcome and are not sent again (FR-015).
- Q: Is the person told about that batch later? → A: Yes. Each next start of the studio names it, with what is left and its folder, until it is
  finished or the person puts the notice away; no start sends anything (the lead, reversible; FR-018).
- Q: Does Approve start the pilot of an opened batch? → A: No. In a batch opened again Approve only records, also when no song was tried; only
  the window that planned the batch starts the pilot with its approval (FR-006).
- Q: What happens to a batch that is paused, waits for Release or ended early by itself? → A: It waits for the person when nothing runs, songs
  are left that were never tried, and the person didn't press Stop, whatever the state is called (rulings 326 and 347, reversible): a new
  request shows it and is refused, the status bar names its state, and closing the studio says what is left and asks (FR-008, FR-016).
- Q: What when the person calls the log-off off? → A: The windows say that Windows was closing and paused the batch, and which button goes on.
  From the first key or press, at the latest after a minute, closing the studio asks again (FR-015).
- Q: What when the person presses Continue while the studio waits to close? → A: The studio stays open and says so; the studio doesn't say that the batch goes on, because its round may have ended (FR-009).
- Q: Is a song with a start in the event log, but without a folder, "not tried"? → A: No, it is uncertain; otherwise it would be paid twice (FR-017).
- Q: Where are the songs of a batch that gave way or whose window went? → A: In their folder, and the studio names it then (FR-008).
- Q: Does a held song (refused by Claude, or an incomplete reply) count among what is left? → A: Yes, on its own: it is paid, there is no
  finished song, and Resume doesn't send it. One whose join a person accepted doesn't count (FR-016, FR-018).
- Q: The person calls the log-off off. Does the next start still say that Windows ended the session? → A: No (FR-018).
- Q: Continue on the Run page ends the Stop of the batch window. Can the batch still be given up there? → A: Yes, with Stop (FR-008).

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
5. **Given** a hidden batch, **When** its run ends, **Then** the studio says how, and "Show the batch" stays, whatever the end was, until the
   window is shown or a new batch takes its place.
6. **Given** a running batch, **When** the person closes the studio, **Then** the same question comes without "Keep going"; Enter and Esc keep
   the studio open and the batch running; "Stop after the current song" stops the batch, and the studio closes when the songs under way have
   ended.
7. **Given** a running batch whose records can't be read, **When** the question comes, **Then** it says that the number of songs left can't be
   read and that they may go on being sent.
8. **Given** a run of the Run page, **When** its page is left, its panel is closed or floats, or it was never opened, **Then** "Show the batch" and
   "Stop the batch" are in the status bar and work, and closing the studio asks.
9. **Given** the Run page in a window of its own with songs under way, **When** that window is closed, **Then** the question of scenario 1 comes,
   with Back preset; Enter and Esc change nothing.
10. **Given** a hidden batch that is being made or waits for Release, **When** the person asks for another batch, **Then** the hidden window comes
    back and nothing is planned.
11. **Given** a running batch, **When** Windows ends the session, **Then** no further song is started, no question is shown, and the batch is
    paused, not stopped.
12. **Given** a batch whose Pause was asked while songs are under way, **When** the question comes, **Then** it says that the others wait for
    Resume, not that they go on being sent.
13. **Given** a batch that is paused or waits for Release, **When** the person closes the studio, **Then** a question says what is left and that
    the batch window can't go on with the batch afterwards; Enter and Esc keep the studio open. A hidden one says "waits for Release" or "paused".
14. **Given** a running batch and a song with unsaved changes, **When** the person closes the studio and stays because of the song, **Then** the
    batch was not asked about and goes on.
15. **Given** a hidden running batch, **When** the studio is killed and started again, **Then** nothing is sent; the songs under way are
    uncertain and the others not tried.
16. **Given** a batch whose login or limit ended the step with 3 songs never tried, **When** the person looks at the window, asks for another
    batch or closes the studio, **Then** Resume and Stop are offered, the window comes back, and the question says that the 3 songs aren't
    sent until Resume, and that 8 others ended without a song and aren't sent again by Resume; Resume sends these 3 once each and nothing
    else.
17. **Given** a pilot whose Release was refused because Claude Code isn't connected, **When** the person connects it and presses Resume,
    **Then** the other songs are sent once each; after Stop instead, closing the studio doesn't ask.
18. **Given** two running batches, **When** Windows ends the session, **Then** both are held before the file of either is written.
19. **Given** a done batch, **When** the person closes its window, **Then** nothing says that it is kept, and its button goes.
20. **Given** a batch that the end of a Windows session paused with 3 of 15 songs not sent and 8 under way, **When** the studio starts again,
    **Then** the status bar says that a batch isn't finished; pressed, it names the 3 songs, the songs without a certain outcome, the folder
    and how to go on or that the batch window can't. Nothing is sent. It comes at each start until the batch is finished or the person presses
    "Don't show again".
21. **Given** a batch that was paused because Windows was closing, **When** the person calls that off and goes on in the studio, **Then** the
    window says "Windows was closing, so the batch was paused. Press Resume to go on.", and closing the studio asks.
22. **Given** the studio waits for the songs under way in order to close, **When** the person presses Continue on the Run page, **Then** the
    batch goes on, the studio says that it stays open, and it doesn't close when the batch ends.
23. **Given** a Stop that couldn't be written, **When** the words say "Try Stop again", **Then** the Stop buttons of the status bar and of the
    window can be pressed again; closing the studio names the reason too.
24. **Given** a pilot whose login ended the step, **When** the person closes the studio, **Then** the question says that the other songs wait
    for Release and that Resume comes first; Resume then sends nothing and Release is available.
25. **Given** a stopped batch, hidden or not, **When** a new request takes its place, **Then** nothing says any more that "Show the batch"
    brings it back.
26. **Given** a batch that ended by itself and that the Run page or another program goes on with, **When** the person closes the studio,
    **Then** the question says that it is being made there and may go on sending songs, not that nothing is sent.
27. **Given** a batch of 12 with song 5 named as started in the event log, whose song folder is missing, and 7 songs never tried, **When** the
    person presses Resume or Release, or the batch is started again, **Then** song 5 is shown without a certain outcome and isn't sent, the 7
    are sent once each, and closing the studio before that counts song 5 among the songs without a certain outcome. (Built with MG-4833.)
28. **Given** a stopped batch with 3 songs never tried, **When** the person presses Continue on the Run page and then asks for another batch,
    **Then** the batch window comes back with Resume and Stop, and after Stop there the new request is planned; none of the 3 is sent.
29. **Given** 8 songs that are held and 3 never tried, **When** the person closes the studio, **Then** the question names both numbers and says
    that Resume doesn't send the 8 again; the box of the next start names them too.
30. **Given** a log-off that paused a batch and was called off, **When** the person has pressed a key or a mouse button, **Then** no later
    start names the batch for it.
31. **Given** Release or Resume whose start is refused after the person pressed Stop, **Then** the batch is stopped and Resume is available.

### Edge Cases

- Known limit until User Story 1 is built: a pilot that waits for Release can't go on in the studio after the studio has closed, not on the Run page either. The
  question before closing says that the batch window can't go on and where the songs are. When Windows ends the session nobody is asked; the
  box of the next start says it then.

- Another program is making the batch: it can be looked at, and nothing can be sent from this window until that ends.
- The batch is already open in the window: the list shows that window and opens no second one.
- A folder from before this feature has no file describing the AI. The Run page opens it as before, with the files the person chooses there. For
  opening it again in the batch window: for Claude Code it is taken from the plan itself; a file that is there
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
- **FR-005**: Resume MUST be offered after Pause, Stop and every early end or refused start while songs were never tried, and MUST send only those.
- **FR-006**: Approve MUST be offered again when the approval is missing, unreadable, older than 24 hours, or given for another program,
  login or model; until then no start may happen from the window. In a batch that was opened again Approve MUST only record; only the
  window that planned the batch starts the pilot with its approval.
- **FR-007**: Rerun song MUST be offered for a chosen held, failed, refused or uncertain song, and for one whose stored
  answer is missing or changed, and MUST make exactly one new attempt; for
  an uncertain song only after Yes to the existing question about a second charge.
- **FR-008**: Close, X and Esc during a run MUST ask as in User Story 4, with the number of songs not made yet and of songs already started;
  "Show the batch" MUST be visible while the window of a batch that was begun is hidden, until it is shown or a new batch takes its place, and
  "Stop the batch" while its songs are being made. A new request MUST NOT take the place of a batch that is running, or that has
  songs never tried, or a number of them that can't be read, unless the person pressed Stop on it. A done batch whose window the person
  closes is not kept. A Stop
  that was already asked is not asked about again. When a batch gives way or its window goes, the studio MUST name the folder that keeps its
  songs; the question before a Stop MUST name it too.
- **FR-009**: Closing the studio during a run MUST ask as in User Story 4; Enter and Esc MUST change nothing. A studio that waits for a batch in
  order to close MUST stay open, and say so, when the person lets a batch go on. A Stop button MUST stay available while its request
  couldn't be written.
- **FR-010**: Messages of the window MUST name its own buttons for going on, not commands. Only where the studio has no way (a held song of a batch
  whose folder has no description of the AI) may they name the command.
- **FR-011**: A batch that another program is making MUST be shown without a way to send.
- **FR-012**: A changed song or plan MUST be refused as today.
- **FR-013**: When the number of songs left can't be read, the question MUST say so with the reason, and the status bar MUST NOT show a number.
- **FR-014**: FR-008 and FR-009 MUST hold for a run of the Run page as well, whether its page is behind another, closed, floating or never shown.
- **FR-015**: The end of a Windows session MUST pause every running batch, all of them in memory first and then with their files, without a question and
  without holding the session up. A window that ends while Pause was asked MUST NOT turn it into a Stop. The windows MUST
  say who paused the batch, and closing MUST ask again once the person is back.
- **FR-016**: Closing the studio MUST say what is left of a batch of the batch window that has songs never tried, or songs held right before Claude Code started (MG-4562), and that the person did not stop, and
  ask: the songs never tried, those that are held, those that ended without a song or without a certain outcome, and which button comes first. An idle batch of
  the Run page is not asked about, because it can be started again. The batch question MUST come after
  the questions about AI answers and unsaved changes. Until an earlier batch can be opened (User Story 1), the questions MUST say that the
  batch window can't go on with the batch after the studio has closed, and MUST name the Run page where that page can: the batch has songs
  never tried that wait for no Release, and its folder describes the AI and the songs. FR-018's box says the same.
- **FR-018**: After the end of a Windows session, every next start of the studio MUST name each batch that was being made, and each batch of the
  batch window that waited for the person then: the number of songs never tried, of songs that ended without a song, of held songs and of songs without a certain outcome, the folder, and how to go on or that the studio
  can't. It MUST stay until the batch is finished or the person puts it away, and it MUST send nothing. When the person calls the
  end of the session off, the batch is no longer named for it; that counts from their first key or press, because a log-off can take
  longer than a minute. Songs held right before Claude Code started count as left: the box says how many, and how one is made.
- **FR-017**: A song that the event log names as started MUST count as uncertain when its folder is missing, and MUST NOT be sent by Resume,
  Release or a new start. (Built with MG-4833.)

### Key Entities

- **Batch folder**: the plan, the sentence, the song list, the description of the AI, the approval, the release and one record per attempt.
- **Batch state**: planned, waiting for release, running, paused, stopped, ended early, done; read from the folder, never guessed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After closing and starting again, 100% of the unsent songs of a batch can be sent, each once; no finished song is sent again.
- **SC-002**: In every scenario above, the number of songs sent equals the number the person asked for with that button.
- **SC-003**: A batch with an old approval goes on with two presses (Approve, then Resume or Release).
- **SC-004**: While a batch of the batch window or of the Run page runs, there is no state of the studio in which neither its window or page nor
  "Show the batch" is visible.

## Assumptions

- FR-017 is built by MG-4833 in the shared runner; the reopening of a batch (User Story 1) must not join before it.
- A song in a song folder that can't be saved is asked about only when the save was tried, which is after the batch question.
- The file of FR-001 is written from this part on, because a song that MG-4852 holds at its last look is made again on the Run page, which
  needs it. The Run page fills in both files of such a folder.
- The first key or press in the studio counts as the person being back. A studio closed from the taskbar without one, within a minute after
  the end of the session was announced, isn't asked about a batch that is already paused. No further song is sent: the Pause holds in memory
  and in the folder before that, only songs already started are waited for, and the next start names the batch. If the folder refused
  the PAUSE file, the next start names it all the same, and nothing is sent without a press.
- The list is in the Tools menu; it reads only the studio's own batch folder.
- Approving again and going on are two presses, so an approval never sends by itself.
- New words about approval are a commit of their own and wait for the owner's yes; until then the window keeps today's words there.
- The question about a rerun's second charge and the other question boxes belong to MG-4864, announcements in general to the finding AA-8.
