# Feature Specification: Compose with Claude keeps a call record when the song has no song folder

**Feature Branch**: `feat/mg-5309-compose-without-folder`

**Created**: 2026-12-28

**Status**: Draft

**Input**: MG-5309 (row 340 of the gap table; rulings 514, 515 and 516). "Compose with Claude in a song without a song folder sends and
keeps no call record, so after a crash nothing says that a request may have been billed, and the person's own limits begin again at each
start. A call record outside the song, written before the request leaves; the next start says once that a request may have been
billed; the limits count it across restarts."

## Background

**Generate > Compose** with Claude sends one paid request for a plan and, when the plan can't be used, one more (the repair). In a song that
has a song folder, each of these requests is entered in the song's cost record before it leaves. The record counts for the person's limits,
also after a restart, and a request that a crash cut off stays in it at its highest possible cost.

A song without a song folder (a new song, or one opened from a project file) has no such record. Compose sends all the same, because
its answer has a place of its own (MG-4802). The window counts the requests only in memory. After a crash nobody learns that a request may
have been billed, and the person's limits start again at zero.

This feature gives those requests the same kind of record, in one place outside the songs.

## Clarifications

### Session 2026-12-28 (rulings of the lead)

- Q: Which record? → A (ruling 515): the cost record that Compose already uses in a song folder, kept in one store outside the songs, beside
  the kept plans. Not the record of the AI verbs: that one checks cost only and belongs to another limit.
- Q: Do songs without a song folder count apart? → A (ruling 515): no, they share one count. They have no identity that lasts, so the
  studio can't tell them apart. The drawback is that several such songs use up one limit. Reversible; the owner is asked before this joins.
- Q: What happens to the record when the song gets a song folder later? → A (ruling 515): nothing is copied or moved. See FR-012.
- Q: Which requests are entered? → A: those of Compose with Claude. Compose with a local model reaches only this computer (MG-4802) and
  costs nothing, so it needs no record.
- Q: How does one studio know that another one is still running? → A (agreed 2026-12-28): each window holds a lock of the operating system
  that ends with the program, also after a crash. All requests stand in one store, so one check sees them all.
- Q: What if the record is damaged or gone although it was there? → A (agreed 2026-12-28): nothing is sent, the person is told, and there is a way
  on, as with the shared cost record of the AI verbs (FR-009, FR-010).

### Session 2026-12-31 (ruling 596 of the lead, built with MG-4878)

- Q: Do free requests stand in this record? → A: those of the assistant and the roles to a model on this computer, yes: time, model, kind and end, no text. Ruling 515 stays for Compose with a
  local model (FR-014). They never count toward a cost, a limit or the number of paid requests, and never change the state of a paid one.
- Q: Are they "earlier entries" (FR-009, FR-018)? → A: no. The sign of earlier entries is written only for requests that may cost, before the first of them is entered; if it can't be, that request
  isn't sent. So a record that held only free requests and was deleted is a first time, and one that held a paid request is missing, as before.
- Q: What if paid requests stand in the record and the sign is gone? → A: the studio sees them, writes the sign again at the next start or entry, and never takes that record for a first time.
- Q: And a damaged record? → A: refused as before, also without the sign.

### Session 2026-12-28 (clarify)

Answered with the recommended default (lead rule: reversible choices are not asked).

- Q: How are several requests named at one start? → A: in one notice, one line each, the oldest first, at most 10 lines, then how many more; closing
  it counts for all of them, also the ones that are only counted.
- Q: How long do the rows stay? → A: always; the studio never deletes them. The person may delete the folder; then the record is missing, and Start a
  new count is the way on.
- Q: What if the record is busy for more than 5 seconds at the start of a studio? → A: the start goes on without a word about it, changes
  nothing, and the next start names the requests.
- Q: What if two studios start at the same moment? → A: both may show the notice; no request is lost and none is counted twice.
- Q: Which record is damaged, and which one only can't be used at the moment? → A (after the outside reading): FR-018 has the closed list. Whatever
  isn't on it can't be used now; the person tries again, and Start a new count never replaces it.
- Q: What about requests that were cut off and stand only in the damaged record? → A (after the outside reading): the question before the record
  is replaced names those that can still be read, and says it when not all of them can (FR-019).
- Q: May this window's own count start again when the shared record is of a newer version or can't be opened now? → A: with a newer version yes, because it also
  holds back a model on this computer, and nothing else would help; the shared record stays. When the record can't be opened now, nothing changes.
- Q: Does a window that asks no questions send with Compose? → A: as today; the record's rules hold there too, only the notice waits.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person learns that a request may have been billed (Priority: P1)

A person has a new song without a song folder and presses Compose with Claude. While the studio waits for the answer, the program stops. At
the next start the studio says that this request may have been billed. It says so once.

**Why this priority**: it is money that may have been spent without a word.

**Independent Test**: a stand-in provider holds its answer; the studio process is ended; a new studio starts and shows the notice.

**Acceptance Scenarios**:

1. **Given** a song without a song folder and a stand-in for Claude that doesn't answer yet, **When** Compose sends its request, **Then** the record
   already held this request before the stand-in received it.
2. **Given** the program ended while that request waited, **When** the studio starts again, **Then** a notice names the model and the time of the
   request, says that it may have been billed, that it counts against the limits and that it is not sent again.
3. **Given** the person closed that notice, **When** the studio starts once more, **Then** nothing is said about that request.
4. **Given** a request whose answer arrived and was entered, **When** the studio starts again, **Then** no such notice appears.
5. **Given** the program ended after a request was entered but before it was marked as leaving, **When** the studio starts again, **Then** the
   request is entered as not sent, costs nothing and isn't named.
6. **Given** a marker word in the request and in the answer, **When** the answer was entered, **Then** no file of the record holds the word.

---

### User Story 2 - The limits hold across restarts (Priority: P1)

A person has set a limit of requests, tokens or cost. In songs without a song folder they use it up, close the studio and open it again. The limit
is still used up.

**Why this priority**: a limit that starts again at every start is no limit.

**Independent Test**: use up a limit of two requests with a stand-in, restart, press Compose: the stand-in receives nothing.

**Acceptance Scenarios**:

1. **Given** a limit of two requests, both used in a song without a song folder, **When** the studio starts again and the person composes with
   Claude in another song without a song folder, **Then** nothing is sent and the reason names the limit, what was used, since when, and
   "your songs without a song folder".
2. **Given** the same with a limit of tokens, and with a limit of cost, **When** the person composes, **Then** nothing is sent and the reason names
   that limit.
3. **Given** a request that a crash cut off, **When** the limit is checked, **Then** the request counts with its highest possible tokens and cost.
4. **Given** a song that has its own song folder, **When** the person composes there, **Then** only that song's record counts, as today.
5. **Given** a song without a song folder with requests in the record, **When** the person puts the song in a song folder, **Then** the record is
   unchanged, the new song folder holds none of these requests, and the text under the limits says that each song folder has its own count.

---

### User Story 3 - Without a record nothing is sent, and there is a way on (Priority: P1)

The record can't be written, is gone or is damaged. Nothing is sent, the person reads which file is meant, and can go on.

**Why this priority**: a record that guards money must never be guessed (ruling 294), and a dead end would lock the person out.

**Independent Test**: damage the record, press Compose: 0 requests; press Start a new count, confirm, compose: 1 request.

**Acceptance Scenarios**:

1. **Given** the record's folder can't be written, **When** the person composes with Claude, **Then** the stand-in receives 0 requests and the
   reason names the folder.
2. **Given** the studio kept requests there before and the record is gone, **When** the person composes, **Then** 0 requests, and the reason says that
   the record is missing, names the file and names the two ways on: put the file back, or choose Start a new count.
3. **Given** a damaged record, **When** the person composes, **Then** 0 requests, and the reason says that the record can't be read and names the same
   file and the same two ways on.
4. **Given** case 2 or 3 and an open song without a song folder, **When** the person chooses Start a new count and confirms, **Then** a new record begins at
   zero, a damaged file is kept beside it under another name, and the next Compose sends.
5. **Given** case 2 or 3, **When** the person chooses Start a new count and doesn't confirm, **Then** nothing changes and Compose still sends nothing.
6. **Given** case 2 or 3, **When** the studio starts, **Then** it says so before the person composes.
7. **Given** a computer on which nothing was ever entered, **When** the person composes for the first time, **Then** the record is made and the
   request is sent without a question about the record.
8. **Given** the record can't be written, **When** the person composes with a model on this computer, **Then** that model is asked as today.
9. **Given** a record of an older version of MidiGenesis, **When** the person composes after the update, **Then** the record goes on with its count, and
   no text calls it damaged.
10. **Given** a record that can't be opened at the moment, **When** the person composes, **Then** 0 requests, and the reason says to try again. **When** they
    choose Start a new count, **Then** nothing changes. **When** the record can be opened again, **Then** its count is the one from before.
11. **Given** a record of a newer version, **When** the person chooses Start a new count, **Then** that file stays byte for byte, only this window's own count
    starts again, and the text says both.
12. **Given** a damaged record with a request that a crash cut off, **When** the person chooses Start a new count, **Then** the question names that request if
    it can be read, and otherwise says that it can't be shown whether an earlier request may have been billed.
13. **Given** a song with a song folder is open and the record is damaged, **When** the studio starts, **Then** the text says that Start a new count helps
    while a song without a song folder is open.

---

### User Story 4 - Two studios at once don't disturb each other (Priority: P2)

One studio waits for Claude. The person starts a second one.

**Why this priority**: a false "may have been billed" is wrong information about money, and a request that is still running must stay as it is.

**Independent Test**: hold the first studio's request, start a second studio, then let the answer come.

**Acceptance Scenarios**:

1. **Given** a request of a running studio is waiting, **When** a second studio starts, **Then** it says nothing about this request and changes
   nothing in it.
2. **Given** the answer then arrives, **When** the first studio enters it, **Then** the record holds its real use and the plan is used.
3. **Given** one request of the limit is left, **When** both studios compose at the same moment, **Then** exactly one request is sent.
4. **Given** a damaged record and two studios that both ask about a new one, **When** the first gets a Yes and sends, and the second gets its Yes after that,
   **Then** the record of the first one stays with its request, and only one damaged file was put aside.

---

### User Story 5 - Start a new count works without a song folder (Priority: P2)

The limit is used up. The person chooses Start a new count beside the limits, in a song without a song folder.

**Why this priority**: the refusal names this way out; today it says that there is nothing to start again.

**Independent Test**: use up the limit, press the button, compose: the request is sent.

**Acceptance Scenarios**:

1. **Given** a used-up limit and no song folder, **When** the person chooses Start a new count, **Then** the text says that the new count is for all
   songs without a song folder, nothing is sent, and the next Compose is sent.
2. **Given** a song with a song folder, **When** the person chooses Start a new count, **Then** that song's count and this window's count
   start again, as today, and the count of the songs without a song folder stays.

### Edge Cases

- The repair is a request of its own: it is entered, checked and counted apart from the plan request.
- The store is busy because another studio is writing: the send waits for at most 5 seconds. After that nothing is sent, and the reason says so.
- The song gets a song folder while a request waits: the answer is entered where the request was entered.
- The window is closed while a request waits: the window counts as running until its last request has ended or the program ends.
- The record was written by a newer version of MidiGenesis: nothing is sent, the reason says so and names two ways on: use that version, or make a
  song folder. Start a new count leaves the file alone, because the newer version still needs it, and starts only this window's own count again.
- The first start after an update: the record has the older form. It is used, and the first entry brings it to the new form. This leaves a safety copy
  beside it, as with a song.
- Another studio is just making its first entry, or stopped while it did: a record without any content and without the sign of earlier entries is
  the first time, not a damaged record.
- The record can't be opened for a moment, for example because a virus scanner reads it: nothing is sent, the reason says to try again, and nothing is replaced.
- Two studios replace a damaged record: the second one looks again after its Yes and finds the new record. It keeps that one and only starts the count again.
- Another studio waits for an answer while a damaged record is replaced: its request is among those that the question names or can't show. The use of its answer
  can't be entered any more, so the request no longer counts against the limits. That studio says so, and its plan is in Kept AI plans.
- The person puts an older copy of the record back: the count of that copy holds. Known limit.
- A studio that works with another library folder has a record of its own there. Known limit.
- The damaged file can't be renamed, or the new record can't be written: the reason is shown, nothing is sent, and the person can choose Start a new
  count again.
- A notice of MG-4803 or a kept plan (MG-4802) at the same start: each is said; none hides another.
- The window asks no questions (the smoke test and other unattended starts): the notice isn't shown there and stays for the next normal start.
  The smoke test writes nothing.
- The record is busy for more than 5 seconds when a studio starts: the start goes on, nothing is changed, and the next start names the requests.
- Two studios start at the same moment: both may show the notice. No request is lost and none counts twice.
- The answer arrived, but its use couldn't be entered: the request keeps its highest possible cost, no repair is sent, the reason says so, and the
  request is named at the next start. Its plan is in Kept AI plans.
- The whole application data folder is moved, or deleted: the record, its sign and the kept plans go together. After a move the count goes on; after
  a deletion the studio is as on a new computer, and the count starts at zero.
- The person deletes the folder of the locks while a studio runs: another studio can then name a request that still runs. The request keeps its
  highest possible cost, so the limits are never too wide.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every request of Compose with Claude in a song without a song folder MUST be entered in the record before it leaves: the plan
  request and the repair, each on its own. (US1-1)
- **FR-002**: If a request can't be entered within 5 seconds, it MUST NOT be sent, and the reason MUST name the file or folder that is in the
  way. (US3-1)
- **FR-003**: One check MUST cover all requests of all studios that stand in the record, and the check and the entry MUST be one step that no
  other studio can come between. (US4-3)
- **FR-004**: The person's own limits and the built-in limits for requests, tokens and cost MUST count the requests in the record, also after a
  restart and in every window. All songs without a song folder share this count. A song with a song folder counts only its own record. (US2-1,
  US2-2, US2-4)
- **FR-005**: A request without a known end MUST count with its highest possible tokens and cost. (US2-3)
- **FR-006**: At its start, the studio MUST name every request that a studio which has ended left without a known end: the model, the date and
  the time, that it may have been billed, that it counts against the limits, and that it is not sent again. A request that never left MUST be
  entered as not sent and not be named. Several requests stand in one notice: one line each, the oldest first, at most 10 lines, then the number
  of the others. (US1-2, US1-4, US1-5)
- **FR-007**: A request MUST be named until the person has closed the notice once, and not after that. If the program stops while the notice is
  shown, it is shown again. (US1-3)
- **FR-008**: A request of a studio that is still running MUST NOT be named or changed by another one. Whether a studio runs MUST be decided by a
  lock that ends with the program, also after a crash, and never by a time or a process number. (US4-1, US4-2)
- **FR-009**: If the studio entered requests before and the record is missing, or if the record is damaged, of a newer version or can't be used at the
  moment (FR-018), nothing MUST be sent. The reason names the file and only ways on that work in that case:
  missing or damaged: put the file back, or Start a new count while a song without a song folder is open; newer: use that version, or make a song folder;
  can't be used at the moment: try again. The studio MUST also say this at its start. On a computer without earlier entries the record is
  made without a question. (US3-2, US3-3, US3-6, US3-7, US3-10, US3-11, US3-13)
- **FR-010**: Start a new count MUST work without a song folder: it starts the count of all songs without a song folder and of this window
  again, and its text says so. This window's count holds for a model on this computer too, so that limit also has a way on. Where the record is
  missing or damaged, it MUST first ask, naming that earlier requests are no longer
  counted; after a yes it begins a new record and keeps a damaged file under another name. It MUST NOT replace a record of a newer version or one that can't be
  used at the moment. The replacement MUST run in one studio at a time and MUST look at the record again after the yes: a record that is usable by then
  is kept, and only its count starts again. When a step fails, the person reads which one. Only the person can do this. (US3-4, US3-5, US3-10, US3-11,
  US4-4, US5)
- **FR-011**: The record MUST hold no text of a request or an answer, no key, no account name and no path. It holds the model, the way, the
  highest possible and the real tokens and cost, the state, a code for a failure, and the times. The studio never deletes a row. (US1-6)
- **FR-012**: When a song without a song folder gets one, nothing MUST be copied, moved or removed. The earlier requests keep counting for the songs
  without a song folder. The new song folder begins with an empty count; this fresh room is a known limit. While the window stays open, its own
  count still holds. The text under the limits and the user guide MUST say that each song folder has its own count and that the songs without
  one share one. (US2-5)
- **FR-013**: Nothing in this feature MUST send a request again or start one by itself: not the start, not the notice, not Start a new count.
  There is no silent change to another provider either. (SC-006)
- **FR-014**: Compose with a model on this computer MUST go on when the record can't be written, and is not entered in it. (US3-8)
- **FR-015**: Every refusal text about this record MUST say "your songs without a song folder", not "this song". (US2-1)
- **FR-016**: The consent question, the order of the checks before it, the storing of the answer (MG-4802) and the record of songs with a song
  folder MUST stay as they are. One check is added: the record is looked at directly after the place for the answer and before the consent
  question. The existing tests stay green. Changed are only the places that hold a sentence or a list which this feature changes: `newCountButton` and
  `paramsNewCount` (the sentence beside the button) and `newCountNoSong` (Start a new count now does something without a song) in
  `test_mg4650_song_limits`, and the list of question boxes in `test_safe_questions`, which gets the new question with its Enter and Escape test
  and the new notices. (US2-4)
- **FR-017**: The guide pages for limits and for "Where copies are kept" MUST name the record, what it holds and who controls it. Checked by
  reading, with the wording list.
- **FR-018**: A record MUST be called damaged only in these cases: its content can't be read as a record (a damaged file, a database of another
  program, or tables without a valid version), or the sign of earlier entries is there and the file has no content. A record of an older version MUST be used.
  A newer version has its own rule (FR-009). Every other failure to open, read or write MUST be treated as "can't be used at the moment": nothing is
  sent and nothing is replaced. (US3-3, US3-9, US3-10)
- **FR-019**: Before a damaged record is replaced, the question MUST name every request without a known end that can still be read from it and wasn't named
  before: model, date and time, and that it may have been billed; one line each, the oldest first, at most 10 lines, then the number of the others, as in FR-006.
  If the record is missing, or not all of it can be read, the question MUST say that it can't
  be shown whether an earlier request may have been billed. (US3-12)
- **FR-020**: When the list of budgets or of requests can be read only in part, reading it MUST be an error, never a shorter list. This holds for
  song folders too: with such a list no request is entered or sent and no new count starts. Whether a song opens MUST NOT depend on these lists or
  on the list of events. (US3-3)

### Key Entities

- **Record of the songs without a song folder**: one store in the application data folder, beside the kept plans; one row per request.
- **Request row**: model, way, state (entered, leaving, ended, not sent, end unknown), highest possible and real use, times.
- **Told mark**: says that the person has closed the notice about a request.
- **Sign of life**: one lock per studio window, held as long as the window or one of its requests lives.
- **Sign of earlier entries**: a small file in the application data folder, outside the record's own folder. It says that the record existed, so
  a missing record is noticed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a crash during a request, the next start names it 1 time, and the starts after the notice was closed name it 0 times.
- **SC-002**: With a used-up limit of requests, of tokens and of cost, 0 requests are sent after a restart, in each of the three cases.
- **SC-003**: In every case of User Story 3 where the record can't be used, 0 requests are sent, and after the way on 1 is sent.
- **SC-004**: With one request left and two studios that compose together, exactly 1 request is sent, in 20 of 20 tries.
- **SC-005**: A marker word put in the request and in the answer is found 0 times in all files of the record.
- **SC-006**: 0 requests are sent by any start, notice or new count.
- **SC-007**: For each protection the evidence names a run in which its test failed without it: the commit of the test before the code, or, only after
  the owner's own yes, a planted fault from the plan's list. Where neither exists, the evidence says that it is missing. A test that is red only because nothing exists yet
  doesn't show that the second look, the record lock or the closed list protects anything; the evidence says this for each of the three until the owner allows the faults.
- **SC-008**: With a damaged record and two studios that both get a Yes, 0 entered requests are lost.
- **SC-009**: With 60 entered requests, a limit of 50 and a damaged page in the middle of the list, 0 further requests are entered.

## Assumptions

- Compose with Claude is the only paid way that sends a song's request without a song folder and without a record. The other paid ways are
  held there (MG-4707 FR-010), and the window New song with AI keeps the record of the AI verbs (MG-4716). The connection test sends no song
  and keeps the window's count.
- The moment from which the limits count is the one that MG-4650 keeps for all songs.
- MG-5306 (the sign of a running studio in the AI verbs' record) isn't needed first: this feature uses the kind of lock that song folders
  have, which belongs to the open file.
- The number in the status bar of requests with no known outcome (MG-4558) stays the number of the open song. The requests of this feature are
  named by the notice of FR-006.
- A power cut can lose what the disk itself has not yet stored; the record is written with the same care as a song's record.
- All new words are defaults for the owner. Those about money, limits and billing wait for the owner's yes, on a commit of their own
  (`C:/GIT/MidiGenesis-tmp/closeout/words-5309.md`).
- MG-4707 FR-010 stays true: it says that Compose with Claude isn't held.
- Evidence: the test log of the gate names each test of the plan's table. Planted faults need the owner's own yes and then have a log of their own.
