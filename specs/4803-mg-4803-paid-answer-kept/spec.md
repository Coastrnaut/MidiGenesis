# Feature Specification: A paid answer counts as kept only once it was kept (Claude API verbs)

**Feature Branch**: `feat/mg-4803-paid-answers-kept`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4803. "An AI verb call on the Claude API is closed as 'stored' only after its answer was kept; a call without
that record is named when the song opens. LOST PAID ANSWER." Found by reading (sweep L, finding 3). It sits on MG-4716
(open paid calls shown at reopening) and meets MG-4776 (damaged lines of the call record) in the same file.

## Background

An AI verb (Create, Edit, Ask and the others of the AI panel, and the two sends of the brief editor) that goes to the Claude
API leaves two lines in the call record of its song: one before the send ("open") and one when the answer arrives ("close").
The answer itself is stored later: an edit as a candidate of the song, a new song when the person applies it. An answer to a
question, a refused answer, a cut-off answer and an answer that came with a cancel stay in the window only. When the program
stops in between, the call is closed and paid, the text is gone, and nothing tells the person.

## Clarifications

### Session 2026-12-25

Answered with the recommended default (lead rule: reversible choices are not asked).

- Q: Is the closing line itself held back until the answer is kept, or does a second line say it? → A: a second line; the call's end and its money stay recorded at once, so a waiting answer never looks like a call with no known outcome, and a resend stays refused.
- Q: Does an answer to a question count as kept once it was shown? → A: no; the window itself says that it is only there, and asks before it drops it.
- Q: How often is a lost answer named? → A: until the person closed the notice with OK once (FR-006).
- Q: Should the studio save the answer's text in the record's folder? → A: no; the Claude API route keeps no text, and that is the owner's to change (Assumptions).
- Q: Does an encrypted copy in the song's transcripts count as kept? → A: no; the studio can't show its text (the user guide says so), so the person can't get it back today.
- Q: Is anything said when the "kept" line can't be written? → A: not at that moment; the call is named at the next opening (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A lost paid answer is named (Priority: P1)

The studio stops (crash, power, kill) after a paid answer arrived and before it was kept. When the person opens the song
again, the studio names the request, so that they know that they paid, what it cost, and that the studio did not send it again.

**Why this priority**: paid work vanishes without a word today.

**Independent Test**: send with a stand-in for the Claude API, stop the program right after the answer arrived, open the song.

**Acceptance Scenarios**:

1. **Given** a song whose request was answered and the program killed before anything was kept, **When** the song opens,
   **Then** one notice names the request with its time, model, key label and cost, says that there is no
   record that the answer was kept and where to look first, and nothing is sent.
2. **Given** that notice, **When** the person closes it with OK and opens the song again, **Then** the request is not named again.
3. **Given** the same record and a window that asks no questions, **When** the song opens, **Then** a status line gives the
   number of such requests, and the next opening gives it again.
4. **Given** another song with such a request, **When** this song opens, **Then** the other song's request is not named.
5. **Given** an answer in the New song with AI window whose song was never stored in a folder, **When** the program was killed
   and that window opens again, **Then** the notice names the request there: no song would ever open for it.
6. **Given** the same loss and a person who never opens that window again, **When** the studio starts, **Then** the notice names
   the request and says where to look; after OK neither the next start nor that window names it again.

---

### User Story 2 - A kept answer is never named (Priority: P1)

The person works normally: applies, keeps, saves or drops answers. Reopening the song says nothing about them.

**Why this priority**: a false alarm about money at every opening would make the true one worthless.

**Independent Test**: go through each way to keep an answer, then open the song: no notice.

**Acceptance Scenarios**:

1. **Given** an edit that the studio kept as a candidate, **When** the program is killed at the preview and the song opens,
   **Then** nothing is named and the candidate is there.
2. **Given** a new song made by the AI and applied, **When** the song opens later, **Then** nothing is named.
3. **Given** a new song made by the AI, not applied, **When** the program is killed at the preview, **Then** the request is named.
4. **Given** an answer to a question that the person saved as a file, or dropped in the "isn't saved" question, or deleted,
   **When** the song opens later, **Then** nothing is named.
5. **Given** transcripts are on for the song and the answer was not kept otherwise, **When** the program is killed, **Then**
   the request is named: the song holds an encrypted copy, but the studio can't show its text, and the notice says so.
6. **Given** a song that the new-song window holds in memory only, **When** the AI's song is applied to it and the program is
   killed before it was stored in a folder, **Then** the answer does not count as kept.

---

### User Story 3 - The record stays truthful when something fails (Priority: P2)

**Why this priority**: the record is the only witness; a wrong "kept" hides a loss.

**Independent Test**: make each storing step fail and read the record.

**Acceptance Scenarios**:

1. **Given** the candidate can't be stored, **When** the answer arrives, **Then** no "kept" line is written.
2. **Given** saving to a file fails, **When** the person tried it, **Then** no "kept" line is written.
3. **Given** the "kept" line itself can't be written, **When** the song opens later, **Then** the request is named (one naming
   too many, never one too few).
4. **Given** a record written by an earlier version, **When** the song opens, **Then** its closed requests are not named.

### Edge Cases

- The answer brought no text (a failure, a cancel before anything arrived): there is nothing to keep, and it is not named.
- Part of an answer came with a failure or a cancel: it was paid for, so it is treated like a whole one.
- The person changes the AI settings or opens another song while the answer waits in the window: the "kept" line still goes
  to the record of the song and call that it belongs to.
- The person discards an answer while closing, and a later question keeps the window or the studio open: the answer is still
  there, so nothing is recorded; `dropped` is written when the window closes, or the next answer takes its place.
- An answer is kept twice (a candidate, then applied): one line is enough; more lines do no harm.
- An applied song could not be stored after all: the earlier "kept" line was not written yet, because it is written only when
  the song is in its folder.
- The brief editor's send brings up to two answers for one press (the song and its repair): each has its own call and line. The
  first song is on the draft line before the studio asks about the repair, so its line is written before that question.
- The answer is still on screen in another studio window, or in this one: the notice
  says to look there first.
- A stand-in's answer (never charged): recorded in the same way and named as "mock, never charged".
- More requests than fit: at most 20 are listed, then "and N more answers, named the next time"; OK marks only the listed ones.
- A damaged "kept" line: the request is named (the safe side).
- A record of a new song that can't be read, or not in full: a loss may be hidden there, so the studio says how many such
  records there are, at each start and when the New song window is made (a status line; in the notice when an answer is named).
  A song with a folder says it about its own record when it opens (MG-4776).
- A song that got its folder later: its earlier calls are named as made "for a song that had no folder then".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The closing line of a Claude API verb call MUST say whether an answer arrived: `arrived` when any text came
  (whole, cut off, refused, or with a failure or a cancel), else `none`. The line is still written as soon as the call ends,
  with the money booked as before; it never says that the answer was kept.
- **FR-002**: A separate line MUST record that the answer was kept, and how: `in_song` (kept candidate, applied song, a song
  on the draft line of the open song, or a brief in the song's record), `file` (the person saved all of it) or `dropped` (the person discarded or deleted it, or let it go where the studio asks
  no question). It MUST be written only after that storing succeeded or that choice was made.
- **FR-003**: `in_song` MUST NOT be written while the song itself is only in memory (the new-song window before its folder is
  stored).
- **FR-004**: The "kept" line MUST go to the record of the song and call that the answer belongs to, also after the panel
  changed its AI connection, its song or its settings.
- **FR-005**: When a song opens, every call of that song that was answered and has no "kept" line MUST be named in the notice of
  MG-4716, in a group of its own: open time, model, key label, cost (or "cost unknown"), and "mock, never charged" for a
  stand-in. A call was answered when its closing line says `arrived`, or when it has no closing line, its opening line says that
  the studio writes "kept" lines (`answers_recorded`), and its budget journal shows it as charged. The title is MG-4716's when an open request is listed;
  with answers and no such request, also beside a damaged line, it names the answers. The notice MUST NOT say as a fact that an
  answer is lost: it says that no record shows it was kept, and where to look first. The count of calls with an unknown outcome
  MUST NOT include them.
- **FR-006**: After the person closed that notice, the studio MUST write a line `told` for each such call, and it is not named
  again. A window that asks no questions shows a status line with the number and writes nothing. Reading the record writes
  nothing. Open calls keep MG-4716's rule: they are named at every opening and nothing is written about them.
- **FR-007**: Nothing in this feature may send, resend, book, settle or close a call. A call with an answer that was not kept
  is not an uncertain call: MG-1364's resend MUST be refused for it, whether its closing line, its answer line or only its
  charged reservation in the budget journal shows that it was answered (the same test as in FR-005).
- **FR-008**: The record MUST NOT hold any text of the request or the answer, nor a file path: only the call's number and id,
  the way and the time.
- **FR-009**: A closing line without the statement of FR-001 (earlier versions) MUST NOT be named.
- **FR-010**: A "kept" or `told` line that can't be written MUST change nothing for the person at that moment; the call is named at the
  next opening. The line MUST NOT make a record: when the record is missing or holds no opening line of the call, nothing is
  written. The same holds for the closing line (ruling 367: only the opening line of a request may make the record).
- **FR-011**: Every reader of the call record MUST accept the new line. An answer line proves that the answer arrived: such a call is
  no longer an open call, also without a closing line.
- **FR-012**: Tests MUST use the scripted stand-in only and make no outbound connection.
- **FR-013**: The opening line of a call made for a song that is only in memory (the New song with AI window) MUST say so
  (`unsaved_song`). Such calls with an answer not kept MUST be named, with the same rules (one notice, OK marks them, a status
  line in a window that asks no questions), at the studio's next start or when the New song with AI window is next made, whichever comes first and whichever song they
  were for. That notice MUST say where to look (recent songs, a saved file, an open New song window) and in which folder the record is.
  A request of that window that has no closing line and no answer line MUST be named in the same notice too, in the groups of
  MG-4716, at each start, because no song will ever open for it. It MUST NOT be marked as told. While another studio window is
  open, the request may still be running, and the notice says so. One that ended without a charge is left out.
- **FR-014**: A record that can't be read in full and may belong to such a song MUST be counted and said (Edge Cases); it is
  never repaired, and nothing is written about it. A record that is gone although the budget journal of the same song shows requests
  counts too, and so does one that holds a closing or an answer line without its opening line.

### Key Entities

- **Closing line**: as before, with the statement whether an answer arrived.
- **Answer line**: call, id, the way (`in_song`, `file`, `dropped`, `told`), time.
- **Answer not kept**: a call that was answered (FR-005) and has no answer line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100 % of the tested stops between arrival and storing (edit whose candidate failed, new song, question,
  refused answer, brief editor) the next opening names the request, with 0 requests sent.
- **SC-002**: In 100 % of the tested ways to keep or drop an answer the next opening names nothing.
- **SC-003**: After OK, 0 of the named requests are named again.
- **SC-004**: 0 bytes of answer or request text in the call record in every test.

## Assumptions

- The text itself is not saved by the studio: the Claude API route keeps no text by design (MG-3655, MG-4260), and storing it
  in plain form would be a privacy change that only the owner can decide. The notice therefore names the loss; it can't undo it.
- Marking the calls as told on OK is a lead decision, reversible: MG-4716 names open calls at every opening because their
  outcome can still be settled; a lost text can't come back, so one naming is enough.
- An answer to a question that was shown but not saved counts as not kept, as the window itself says ("only in this window").
- The Claude Code route is outside (it saves the text in a file; MG-4610). AI actions that keep their answers in the song's
  own task record (Vary, selection edits) are outside.
- Wording is listed for the owner in the contract; it can be changed without code changes elsewhere.
- MG-4776 treats an unknown kind of line as damaged; it is merged here, and the answer line is one of the known kinds.
- MG-4666 (the person settles an open call) is outside: an open call can still be settled, a lost answer can't come back.
