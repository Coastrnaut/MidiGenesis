# Feature Specification: Requests from a song without a folder leave a record

**Feature Branch**: `feat/unlanded-u3` (first written on `feat/mg-4878-unsaved-song-records`, 9e39b3eada)

**Created**: 2026-12-25. **Rewritten**: 2026-12-31, because main has changed since; the old design is left out (research.md, R1).

**Status**: Draft. The new sentences wait for the owner.

**Input**: MG-4878, found while MG-4727 was written: requests of the assistant, of a role and of "change a marked part" from a song without a folder are recorded nowhere.
Lead, 2026-12-31: a request to a model on this computer gets a record that it was made (time, model, kind; no text of the request or the answer), and the next opening says that
an answer may have been lost. The place is one that exists already; no new store. The answer's text isn't stored, because ruling 474 names three kinds only.

## Words

- **Song without a folder**: a new song, or one opened from a project file (`.mgproj`).
- **Session request**: a request of the composer session, the panel in which the assistant and the roles work.
- **Local model**: a model on this computer. It costs nothing, and the song doesn't leave the computer.
- **The record**: MG-5309's store `compose-calls` beside the library. It holds the requests of Compose with Claude for songs without a folder.
- **Undecided answer**: an answer whose changes the person has neither approved nor rejected. Without a folder it is only in the window.

## Facts on main (2026-12-31)

- A model that may cost money gets no session request without a folder: MG-4749 FR-022, MG-4707 FR-010. So only requests to a local model are left.
- "Change a marked part" needs a song folder. It sends nothing without one.
- A session request to a local model goes without a folder. No record is made, and after a crash nothing says that there was one.
- Closing the studio asks before undecided answers go. No test shows it for a song without a folder.
- MG-5309's record has what is needed: the row before the request, the end after it, a sign of life per window, and a notice at the next start that is shown until it was closed once.
  Its ruling 515 says that a local model "costs nothing, so it needs no record". This feature changes that for session requests only; Compose with a local model stays as it is.

## Clarifications

### Session 2026-12-31

Reversible defaults of the writer; nobody was asked.

- Q: Does a request wait or fail when the record can't be written? → A: No. The local model is free and works without a record today (MG-5309 FR-014 says the same of Compose). The person is told once per window.
- Q: Do these rows count against the limits for Claude? → A: No. The limits count each way for itself (MG-4650), and these rows carry no limit of their own.
- Q: After a crash, which requests are named? → A: those without a recorded end, and those with an answer that was still undecided. An answer that was decided isn't lost.
- Q: And after a normal end? → A: none; the studio asked before it closed.
- Q: What does the list of earlier sends (MG-4727, MG-5354) show? → A: The record can't tell songs apart (ruling 515). For a song without a folder the notice names the last such request and says that all
  such songs share the record.
- Q: What does the record say to somebody who never used Compose with Claude? → A (ruling 596, lead, 2026-12-31): assistant and role requests to a model on this computer stand in `compose-calls` too (time,
  model, kind; no text of the request or the answer); ruling 515 stays for Compose with a local model. They never count toward a cost, a limit or the number of paid requests, and never change the state
  of a paid one. MG-5309's sign file `compose-calls-begun.txt` is written only for requests that may cost, so without one a deleted folder is a first time again. A damaged record stays refused.
- Q: Is the word "crash" used? → A: No: "MidiGenesis ended before ...". The studio can't tell a crash from a power cut or from a session that Windows ended.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After a crash the person learns that an answer may be lost (Priority: P1)

Someone works on a new song with a model on this computer. The program stops while an answer waits for a decision. At the next start they are told.

**Why this priority**: today the answer is gone and nothing says so.

**Independent Test**: a second studio process with a stand-in model is ended by force; the next start shows the notice.

**Acceptance Scenarios**:

1. **Given** a song without a folder and an answer of a local model that waits for a decision, **When** the studio is ended by force and started again, **Then** one notice names the model and the time and says
   that an answer may have been lost.
2. **Given** the studio is ended by force while the request runs, **When** it starts again, **Then** the notice names that request too.
3. **Given** the notice was closed, **When** the studio starts again, **Then** it doesn't come again.
4. **Given** the answer was approved or rejected before the end, **When** the studio starts again, **Then** no notice comes.
5. **Given** the studio was closed normally, **When** it starts again, **Then** no notice comes.
6. **Given** a request of Compose with Claude and a session request were cut off, **When** the studio starts, **Then** each has its own notice, and the sentence about costs is only in the one about Claude.

### User Story 2 - The request can be seen later (Priority: P2)

**Why this priority**: the person who marks a part as private wants to know who had the song.

**Independent Test**: one session request on a song without a folder; read the record and the notice in the window for private parts.

**Acceptance Scenarios**:

1. **Given** a song without a folder, **When** a session request goes to a local model, **Then** the record has one row before the request leaves: time, model, kind; afterwards its end.
2. **Given** such a row, **When** the window for private parts opens for a song without a folder, **Then** it names the time and the model of the last one.
3. **Given** the record can't be written, **When** a session request goes to a local model, **Then** the request goes, the answer comes, and the status line says once that it isn't noted.
4. **Given** a song with a folder, **When** the session sends, **Then** everything is as before and this record gets no row.

### User Story 3 - Closing asks first (Priority: P2)

**Independent Test**: one undecided answer in a song without a folder; close the window; answer the question both ways.

**Acceptance Scenarios**:

1. **Given** an undecided answer, **When** the person closes the studio, **Then** it asks; Go back keeps the window and the answer.
2. **Given** the same, **When** they choose Discard the answer, **Then** the studio closes, and the next start shows no notice.

### Edge Cases

- Two studios run: a request of a running one is not named by the other (MG-5309 FR-008).
- The studio ends while the notice is open: the next start shows it again.
- The person starts another run, which replaces undecided answers: they gave the older ones up; when the new run is decided, nothing waits.
- The record is damaged, missing or of a newer version: session requests to a local model go on; the status line says once that they aren't noted. The start says what MG-5309 says.
- Somebody who never used Compose with Claude deletes the folder `compose-calls`: no notice speaks of paid requests, and the first paid one goes. Somebody who did use it is refused, as in MG-5309.
- Paid requests stand in the record and the sign file is gone: the next start or the next entry sees them and writes the sign again. If it can't be written, a paid request is refused.
- Two studios make the first free and the first paid entry at the same moment: both rows and the sign are there afterwards.
- The record is damaged and there is no sign file: Compose with Claude refuses, with today's words. Better ones for this person are proposed (contracts/words.md), not built.

## Requirements *(mandatory)*

- **FR-001**: Before a session request to a local model leaves a song without a folder, the studio MUST enter it in MG-5309's record: time, model, way and kind. After it, its end. (US2-1)
- **FR-002**: The record MUST NOT hold text of the request, the answer or the song, a title, a key or a path. (US2-1)
- **FR-003**: A record that can't be used MUST NOT hold back, change or repeat a request to a local model. It MUST be told once per window. (US2-3)
- **FR-004**: The studio MUST note when no answer waits for a decision any more. (US1-4)
- **FR-005**: At its start the studio MUST name, in one notice, the session requests of a studio that ended without closing: those without an end and those with an undecided answer, the oldest first, at most 10
  lines, then the number of the others. The notice MUST say that an answer may have been lost, that it cost nothing and that nothing is sent again. (US1-1, US1-2)
- **FR-006**: A request MUST be named until the notice was closed once, and not after that. (US1-3)
- **FR-007**: MG-5309's notice and its question before a new count MUST NOT name these requests, because they can't have been billed. (US1-6)
- **FR-008**: These rows MUST NOT count against a limit for Claude, and MUST NOT meet a limit. They MUST NOT change the state of a paid request. (US2-1, ruling 596)
- **FR-012**: The sign that there were earlier entries (MG-5309) MUST be written only for requests that may cost, before the first of them is entered; if it can't be, that request MUST NOT leave. A free
  request MUST NOT write it, unless paid requests stand in the record and the sign is missing. (ruling 596)
- **FR-013**: Where paid requests stand in the record without the sign, the studio MUST write it at its next start or next entry, and MUST NOT take that record for a first time. (ruling 596)
- **FR-009**: For a song without a folder the notice about private parts MUST name the last of these requests, and say that all such songs share the record. (US2-2)
- **FR-010**: Nothing MUST be sent because of the record. (US1-1)
- **FR-011**: The privacy guide MUST name these requests where it names the folder `compose-calls`, and say what deleting that folder does.

## Success Criteria *(mandatory)*

- **SC-001**: In 100% of the tested ends by force with an undecided answer or a running request, the next start names it once.
- **SC-002**: 0 notices after a normal end or a decided answer.
- **SC-003**: 0 words of the request, the answer or the song in the record.
- **SC-005**: 0 sentences about paid requests for somebody who never sent one, also after the folder was deleted.
- **SC-004**: 0 requests to a local model that are refused because of the record.
