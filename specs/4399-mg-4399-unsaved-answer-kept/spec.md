# Feature Specification: An AI answer that could not be saved is tried again at every save and never lost at closing without a question (MG-4399)

**Feature Branch**: `fix/studio-kept-answers`
**Created**: 2026-12-23
**Status**: Draft
**Input**: MG-4399 (lost paid work; found by reader DD by reading): "an AI answer that could not be saved is tried again only
at the next Approve/Reject/Cancel, never after the song was edited; closing the studio before loses it without a question.
AC: tried again at every save; closing asks; test on the user's way + plant. Follows MG-4103; same closing rule as MG-4260."

## Checked in the code (2026-12-23)

- MG-4103 lists an answer that could not be stored and says "the session's next save tries again". The session saves only
  after a run, a cancel, an approval or a rejection. A save of the song does not try again.
- After an edit of the song the session's save leaves the answer out, because it stores only on the version shown now.
- Closing the window asks nothing about it. The answer is gone.
- Found by reader FF (2026-12-23): MG-4103 stores answers as they arrive only with the AI tools off. They are on by default. A run
  with tools keeps its answers in memory until it ends, so closing the studio during it loses every answer that had arrived, without a
  question. The same holds in a song without a song folder, with tools on or off. Only a run that can be resumed keeps its own records.

## Clarifications

### Session 2026-12-23

No one was there to ask; each answer is a recorded default that can be changed.

- Q: Which waiting changes does the closing question protect? → A: Those of a session that used an AI connection (also a
  local model). Results of an offline session cost nothing and can be made again.
- Q: Is the question asked in a song without a song folder, where a session is never stored? → A: Yes. The loss is the same.
- Q: May a new session replace an unsaved answer after a question? → A: In a song folder it is refused after one more failed try,
  with the reason; rejecting the change is one press and says clearly what is dropped. Without a song folder, or read-only, the
  studio asks first (lead, 2026-12-23; MG-4441).
- Q: Where is the answer stored when the song was edited meanwhile? → A: On the version it was made from, as MG-4103 does
  for an edit during the run. Approving it later is refused as outdated, as for every such change.
- Q: What happens to answers that arrive during a run with AI tools? → A: They are stored as they arrive, as without tools (MG-4103).
  A run that can be resumed stays as it is: its records already hold every answer.
- Q: And a request that is still under way at the close? → A: The studio asks first, as MG-4260 does in the other AI windows. If the
  person closes anyway, the run stops, and the unfinished answer isn't kept.
- Q: Does the question offer to save the answer as a file? → A: No (see Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The next save of the song also saves the answer (Priority: P1)

An AI answer arrives while another program holds the song file, so it can't be saved. It is listed for approval and marked
as not saved yet. As soon as the song can be saved again, the answer is saved with it, without the person doing anything
about the answer. This also holds when the person has edited the song in between.

**Why this priority**: the answer was paid for, and the message on the screen already promises this.

**Independent Test**: the composer session with a scripted stand-in model; the song file is locked by another program
while the answer arrives and free again afterwards; then the person edits the song and saves.

**Acceptance Scenarios**:

1. **Given** an answer that could not be saved, **When** the song file is free again and the song is saved for any reason
   (an edit, Retry save), **Then** the answer is stored in the song, the status says so, and nothing is sent.
2. **Given** the same, but the person edited the song first, **When** the song is saved, **Then** the answer is stored on
   the version it was made from, and the song itself is what the person made of it.
3. **Given** the answer was saved this way, **When** the studio is closed and the song opened again, **Then** the answer is
   listed for approval.

---

### User Story 2 - Closing asks before the answer is lost (Priority: P1)

The song file is still held by another program when the person closes the studio. The studio tries once more. When the answer
still can't be saved, the studio asks before it goes.

**Why this priority**: this is the last moment at which paid work can be kept.

**Independent Test**: the window's own close, with the song file locked and with the file free again.

**Acceptance Scenarios**:

1. **Given** an answer that is not saved and a song file that is still locked, **When** the person closes the window,
   **Then** the question "The AI's answer isn't saved" is shown before anything is closed, and Go back (also Escape) leaves
   the window open with the answer still listed.
2. **Given** that question, **When** the person chooses "Discard the answer", **Then** the closing goes on.
3. **Given** an answer that is not saved and a song file that is free again, **When** the person closes the window,
   **Then** the answer is saved and no question is asked.
4. **Given** no unsaved answer (none came, all are saved, or all are approved or rejected), **When** the person closes the
   window, **Then** no question is asked.
5. **Given** a run with AI tools in a song folder, an answer that has arrived and the next request under way, **When** the studio
   closes, **Then** the answer is listed for approval when the song is opened again.
6. **Given** the same in a song without a song folder, with tools on or off, **When** the person closes the window, **Then** the
   question of scenario 1 comes. Go back leaves the run going.
7. **Given** a request to a paid AI under way, **When** the person closes the window, **Then** the studio asks "The AI is still
   working". Keep the window open (also Escape) leaves the request running. "Stop the request and close" stops the run, and the window
   closes by itself when it has ended, after the question of scenario 1 when an answer is unsaved.

---

### User Story 3 - A new session doesn't replace the answer (Priority: P2)

Starting a new composer session replaces the list of the old one. While an answer of the old one isn't saved, the start is
refused with the reason, or, without a song folder, asked about first (FR-006). Rejecting the change is the way to drop it.

**Why this priority**: one press on Start would lose the same paid work as closing.

**Independent Test**: Start with an unsaved answer while the song file is locked.

**Acceptance Scenarios**:

1. **Given**, in a song folder that can be written, an answer that is not saved and can't be saved now, **When** the person starts
   a new session, **Then** nothing starts, nothing is sent, the answer stays listed, and the status says why and what to do.
2. **Given** an unsaved answer in a song without a song folder, or opened read-only, **When** the person starts a new session,
   **Then** the studio asks first: Go back (the default), Save as..., or Discard the answer; nothing starts before the answer
   (lead, 2026-12-23; MG-4441 builds this question).

### Edge Cases

- The answer brought no change that can be approved (the session refused them all): nothing is unsaved, and the status
  doesn't say that something is listed or saved.
- The save keeps failing: the status keeps saying that the answer isn't saved, once, however often it is tried.
- Another branch is shown: the answer belongs to the session's branch. It isn't written on another branch; it is tried again
  when the person is back on the session's branch. Closing meanwhile asks.
- A song without a song folder, or one opened read-only: nothing of a session can be saved there. Closing asks when an answer
  from an AI connection still waits for a decision. Starting a new session there asks first (US3-2; MG-4441 builds the question).
- An answer waits from a song without a song folder, and a song folder is opened: the answer belongs to no folder. Nothing of its
  session is written there, so the answers that wait in the opened song stay as they are. Closing still asks about it, and a new
  session asks first, as in a song without a song folder (MG-4441).
- Results of an offline session: made by the studio's own engines, they cost nothing and can be made again: no question.
- A run is still under way at the close: answers that have arrived are stored already, or the question comes (scenarios 5 and 6). A
  paid request that is under way is asked about first (scenario 7). When the person closes anyway, its unfinished answer isn't kept.
- Storing an answer fails during the run: the run ends and sends nothing more (MG-4103), and the answer counts as unsaved during the
  run and afterwards, so the close asks about it.
- A run that can be resumed (from a plan, with a song session): its own records hold what arrived, so only the question of scenario 7
  comes.
- A stand-in or a run without AI has no paid request, so scenario 7 doesn't come for it.
- The person closes again while the stopped run is still ending: the window waits and says so, as the other AI windows do (MG-4260).
- Cancel, or going offline, during a run: what had arrived is listed for approval, also in a song without a song folder. The change that
  an offline engine makes in place of the stopped answer isn't an answer and isn't listed.
- A plan that the person approved or rejected isn't unsaved any more while the run goes on.
- The song itself can't be saved either: the question about the answer comes first, then today's question about the song.
- Several unsaved changes: one question for all of them; the question names their number.
- A session with more than 64 changes: all of them are in the song's record and listed when the song is opened again. Only the size of a
  stored draft (1 MiB) bounds the list; a record that is too big isn't written, so its changes count as unsaved and the status says so.
- Resuming an interrupted run isn't a new session: it goes on from the run's own records and isn't refused.
- The stored answer was made for an older version of the song: approving it is refused as today, with the reason.
- Windows logs off or shuts down while an answer is unsaved (lead, 2026-12-23): the person's own edits are kept first (MG-4370), then
  the answer is tried once more to be stored; only if a paid answer is still held by the window alone does the question stay, and the
  log-off waits for it. MG-4441 builds this (today the studio closes without a question). Keeping such an answer by itself,
  without the question, is MG-4451 (later). This is an exception to MG-345 FR-009 (amendment 002 there).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After every successful save of the song, the studio MUST try again to store each change of the composer session
  that waits for a decision and isn't stored, while no run is under way and the session's branch is shown. During a run with an AI
  connection each answer MUST be stored as it arrives, with AI tools on or off, unless the run can be resumed from its own records.
- **FR-002**: When the song has moved on, the change MUST be stored on the version of the song it was made from. The song
  MUST NOT change by it.
- **FR-003**: When everything is stored, the status MUST say so. When not, the status MUST go on saying what isn't saved,
  without growing at each try.
- **FR-004**: At the close of the window the studio MUST try once more, and when a change from an AI connection is still
  not stored it MUST ask before anything is closed, also while a run is under way. The default and Escape MUST leave the window open
  with nothing lost. While a paid request is under way, the studio MUST ask first whether to stop it. When
  a run is stopped, by the close, by Cancel or by going offline, what had arrived MUST be listed for approval.
- **FR-005**: The question about an unsaved answer MUST have the title "The AI's answer isn't saved" and the buttons "Discard the
  answer" and "Go back". The question about a running request MUST have the title "The AI is still working" and the buttons "Stop the
  request and close" and "Keep the window open". These are the words that MG-4260 gives the other AI windows (MG-3939), so once both
  features are in the same studio, all of them ask with the same words and the same rule.
- **FR-006**: A new session MUST NOT replace a session with an unsaved change from an AI connection without a question. In a song
  folder that can be written the studio MUST try once more to save it: when that succeeds, the new session starts; when it fails, the
  start MUST be refused, and the status MUST say why and how to go on. Without
  a song folder, or read-only, the studio MUST ask first: Go back (the default), Save as..., or Discard the answer (lead, 2026-12-23;
  MG-4441 builds this question).
- **FR-007**: The studio MUST NOT send anything to a model by any of this.
- **FR-008**: The status after a run that could not store an answer MUST NOT say that something is listed or saved when the
  answer brought nothing that can be approved.
- **FR-009**: Apart from that, runs, approvals, rejections, locks and refusals of outdated changes MUST behave as today.
- **FR-010**: The user guide MUST say when an unsaved answer is tried again and what the closing question does.

### Key Entities

- **Paid request**: a request to any real AI, also a local model or one that a subscription covers. A stand-in isn't one.
- **Unsaved answer**: a change from a session that used an AI connection, waiting for a decision, that would not be listed after
  the song is opened again: it has no stored copy in the song, or the session's list couldn't be written.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After the song file is free again, 1 save of the song stores 100% of the unsaved changes, with and without an
  edit in between.
- **SC-002**: Closing with an unsaved answer: 1 question about the unsaved answer when it can't be saved, 0 questions when it can; 0 answers lost
  without the choice "Discard the answer". This holds after a run and during one, with AI tools on and off, with and without a song
  folder.
- **SC-003**: 0 requests are sent by a save, by the question or by a refused start.
- **SC-004**: Each planted fault listed in quickstart.md makes the acceptance test named beside it fail.
- **SC-005**: docs/guides/ai-composer.md says when the answer is tried again and names both questions.

## Assumptions

- Needs MG-4260 in the same studio for the "same words everywhere" of FR-005. Without it, the other AI windows still ask with their
  older words. The function that shows their question belongs to their window and its text; the session has its own with the same words.
- "Every save" means every moment at which the song's save state becomes "saved", whatever caused it.
- The closing question doesn't offer "Save as a file...", which the AI windows for a single reply have: a session's change is a whole
  version of the song, and Go back followed by Approve and File > Save does the same.
- Opening another song in the same window keeps today's behaviour (MG-4349 asks about the song); the session's list stays as it
  is until a new session starts.
- MG-3939 owns the question of the AI windows; MG-4260 gave it its words. MG-4441 owns the question at a new session without a song
  folder (FR-006).
- Builds on MG-4103 (answers stored as they arrive), MG-330 (the session's record), MG-1590 (the status names a failed save).
