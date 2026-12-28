# Feature Specification: A paid answer that nothing can store is shown, and nothing closes over it without asking

**Feature Branch**: `feat/mg-5292-paid-answer-shown` (ledger id MG-5292, spec folder `specs/5292-mg-5292-paid-answer-shown`)

**Created**: 2026-12-28

**Status**: Draft

**Input**: MG-5292 (LOST PAID WORK; ruling 497). "When a paid answer has arrived and neither the song nor its answer file can be
written, the person sees the answer in a window and can copy it or save it elsewhere; the window or song doesn't close without
asking. Two places: Compose with Claude Code or the API (MG-4708's lost-answer box, ruling 472; draft in MG-4708's T028) and the
AI song flow, where a plan's answer is dropped. Use what MG-5231 already has (ruling 487: show, copy, save, delete) rather than a
second box."

## Background (facts at 35bed319c2)

- **The composer session** asks a model for each role. Each answer is recorded in the song before it is used. When the song refuses
  that record twice (MG-4708), the run ends, nothing more is sent, and the window says "That answer is lost". The program still
  holds the answer at that moment and then drops it.
- An answer that came from another model than the one asked for isn't used. It is kept among the song's refused answers (MG-4969). When
  the song can't take it, only the reason is said and the text is dropped.
- **Compose with AI** asks a model for a song plan. When the song can't store what follows from the answer, the window says "The answer
  could not be stored, so it is not shown" and drops it. That is so for the first answer and for the one after a repair. The plan
  service can also ask for the rest of a cut-off plan (a continuation, MG-1128); the window doesn't switch that on, so this case is
  held by the core's tests only.
- Neither place writes an answer file. So the song is the only store, and its failure loses the text.
- **The answer box** (MG-4260, MG-5231) shows an answer as it came, says where it is kept, copies, saves and deletes it, and asks
  before the only copy is dropped. The AI verbs panel, the window New song with AI and "Kept AI plans" use it. The two places above
  don't.

## Clarifications

### Session 2026-12-28

Autonomous run: each answer is the writer's careful default (lead decision, reversible), not an answer of the owner.

- Q: One window for all lost answers, or the box in each place? → A: The box in the place where the person was working: the Session tab
  and the Compose with AI tab. The person sees it beside the message about it.
- Q: Which actions count as "a new request to a model in that place"? → A: In the Session tab: starting a session with a model, and
  resuming one. (A free local model asks too: its run could bring an answer that needs the box.) In Compose with AI: asking for a plan,
  asking for a new plan, and retrying a rate-limited request. Going on offline, approving a plan and starting an offline session don't ask and leave the box alone. (Approving a plan can start a session with a model;
  that start asks about the Session tab's own box.)
- Q: What happens to the box after the question before a new request? → A: Save writes the file and goes on, Discard goes on; both empty the
  box when the request begins. Go back changes nothing. So a box only ever holds answers of one run or one plan question.
- Q: The run took a single answer but its checks then refused it, so no change is listed. Is it shown? → A: Yes. Only an answer with at least
  one change in the run's list that was made from this very answer is left out. An earlier change of the same role doesn't count.
- Q: Does a saved answer leave the box? → A: No. It stays with the name of its file until the person deletes it, begins the next request or
  closes the studio. If the saved file is changed or removed meanwhile, closing asks again, as the box does elsewhere.
- Q: Does the box show an answer while the run is still ending? → A: It is shown when the run or the plan question has ended, together with
  the message. What it shows is decided once, at that moment: later decisions about changes, Cancel or another song don't change it, and a
  deleted answer doesn't come back. In the Session tab a running paid request is asked about first when the studio closes, as today. Closing
  during a plan request of Compose with AI cancels it without a question; that is amendment 001 of MG-4441.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A role's answer that the song can't record is shown (Priority: P1)

A composer session runs with a paid model. The song file refuses the record of an answer. The run ends. The person reads the answer in the
Session tab, copies it or saves it as a file.

**Why this priority**: the answer was paid for, and today it is gone although the program still held it.

**Independent Test**: run a session with the stand-in model, make the song refuse the record of the first answer, and read the Session tab.

**Acceptance Scenarios**:

1. **Given** a running session, **When** the song refuses the record of a role's answer, **Then** the Session tab shows all of the answer's
   words and tool calls, names the role, says that it is only in this window, and offers Copy, Save and Delete. No further request is sent.
2. **Given** that answer is shown, **When** the person saves it, **Then** the chosen file holds exactly the shown text, and the box names
   the file.
3. **Given** the run already took the answer's changes into its list, **When** the run ends, **Then** the box doesn't show the answer:
   the changes are listed and closing asks about them as before (MG-4399).
4. **Given** the answer came from another model and the song can't keep it as a refused answer, **When** the run ends, **Then** its text
   is shown the same way.
5. **Given** an answer that the song couldn't store, **When** the run goes on to its end, **Then** no further request leaves. So one run never
   has more than one such answer.

---

### User Story 2 - A plan's answer that the song can't store is shown (Priority: P1)

The person asks for a plan in Compose with AI. The answer arrives, but the song can't store it. The person reads the plan's text in the same
tab, copies it or saves it.

**Why this priority**: one plan is often the largest single answer of a song, and today the window says outright that it isn't shown.

**Independent Test**: ask for a plan with the stand-in model, make the song refuse the write after the answer, and read the tab.

**Acceptance Scenarios**:

1. **Given** a plan request under way, **When** the answer arrives and the song refuses its record, **Then** the tab shows the answer as it
   came, says why it isn't stored, and offers Copy, Save and Delete. No repair is asked for.
2. **Given** a first answer that was cut off and a second that continues it, **When** the song refuses the record of the second, **Then**
   the plan service hands on the two parts joined, in order. (The window doesn't ask for continuations today; the box shows whatever the service hands on.)
3. **Given** the answer needs a repair, **When** the song refuses the record of the repair request, **Then** the first answer is shown and
   nothing more is sent.
4. **Given** a first answer without a plan in it, whose repair request was recorded, **When** the song refuses the record of the second
   answer, **Then** both answers are shown, in order: the song's record holds nothing of the first.
5. **Given** the request failed without any text, **When** the song refuses the record of that, **Then** no box is shown, and the message
   doesn't speak of an answer.

---

### User Story 3 - Nothing closes over the answer without asking (Priority: P1)

An answer is in the box. The person closes the studio or asks for something new, and is asked first what to do with it.

**Why this priority**: closing is the usual next step when a song can't be written, and it would lose the answer after all.

**Independent Test**: with an answer in the box of each place, close the studio, press Go back, then close again and discard.

**Acceptance Scenarios**:

1. **Given** an answer in either box that isn't saved, **When** the person closes the studio, **Then** one question about that answer comes
   before anything is closed: save it as a file, discard it, or go back. Go back is the default and Escape, and keeps the studio open with
   the answer in it.
2. **Given** the answer was saved as a file that still holds all of it, **When** the person closes the studio, **Then** nothing is asked.
3. **Given** an answer in a box that isn't saved, **When** the person starts what would send a new request to a model in that place, **Then** the
   same question comes first. After Go back nothing is sent and the answer stays.
4. **Given** an answer in a box, **When** the person opens, imports or starts another song in this window, changes the branch, or
   uses Undo, **Then** the answer stays in the box: nothing that was only shown is lost by it.
5. **Given** an answer in a box, **When** Windows ends the session, **Then** nothing is asked; the box had said that the answer is only in
   this window.
6. **Given** an answer in the box of the Session tab, **When** the person approves a plan or starts the generation in Compose with AI, **Then**
   the Session tab comes to the front with the same question. After Go back the plan stays approved, no run starts, and the message in Compose
   with AI names the Session tab.

### Edge Cases

- The song can be written again a moment later: the answer isn't stored by itself. It stays shown until the person acts. (Storing it later
  is a separate wish, listed under Out of scope.)
- The answer holds both words and tool calls: both are shown, first the words, then the calls with name and content in their order.
- The answer holds the model's private reasoning: it is never shown, copied or saved, as everywhere else. One exception exists today and stays: a
  server's raw reply that can't be read as an answer is shown as it came (MG-4260), so nobody can say what it holds.
- A safety check refused the answer: its text is shown and never written to a file by the program (MG-4612); saving is the person's own press.
- The answer holds something like a key or a mail address: the box says so above Save, as today.
- Saving the copy fails: the box says why; the answer is still there, and closing still asks.
- The person deletes the answer in the box: it is asked first when no file holds it. The messages no longer say afterwards that it can be read.
- A stand-in's or a free local model's answer: shown the same way. For a model that costs nothing the question says: "This answer is only in this
  window. If you go on, it is lost."
- Another song is shown while the run ends: the message doesn't say that the answers are stored, as long as one is in the box.
- The program or the computer stops: the answer is lost. The box says so before.
- A song without a folder: the composer session keeps its changes in the window as today (MG-4399); this feature adds nothing there, also for an
  answer of another model (no paid model runs without a place for its answers, MG-4749).
- The studio is closed in the moment between the end of a run and the window's word of it: closing waits for that word and then asks (reading C1).
- A run with a free model or a stand-in still goes on when the studio is closed: it ends with the song, without waiting and without a question.
  Nothing was paid, and closing must not hang on it (ruling 507). An answer of it that has already arrived is asked about, as above.
- The person stops a paid request for closing and then chooses Go back at an answer: the window stays, and the run stays stopped.
- The failure also stops the run or the plan request from being marked as ended: the record keeps an unknown outcome, as today, and nothing
  is sent again by itself.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When an answer to a request of the composer session arrived and the song took no record of it, the Session tab MUST show the
  whole answer in the answer box with the name of its role. This MUST hold for an answer that came whole, one that was cut off or refused
  but brought text, and one that came from another model and couldn't be kept as a refused answer. A reply that the song records as failed, or
  that a resumed run leaves open, isn't part of this feature, also when it brought text (MG-5293).
- **FR-002**: An answer with at least one change in the run's list of changes MUST NOT be shown in the box; those changes stay under MG-4399.
  Only changes that came from this answer count, not earlier or carried ones of the same role. An answer that the run used and whose changes
  were all refused MUST be shown.
- **FR-003**: When an answer to a plan request of Compose with AI arrived and the song couldn't store what follows from it, the tab MUST show
  in the answer box all text of this question that no store holds, in the order in which it came. A first answer counts as held only when the
  record of the repair request holds all of its text.
- **FR-004**: The box MUST be the one of MG-4260 and MG-5231, with its words and its actions: show or hide, copy, save as a file, delete.
  No second kind of box is added. One sentence of it changes: for a model that costs nothing, its question doesn't say that the answer was paid for.
- **FR-005**: The shown text MUST hold the answer's words unchanged. Tool calls MUST follow with their name and content. The model's private reasoning MUST NOT be in it.
- **FR-006**: The message beside the box MUST say that the song couldn't store the answer (with the reason, where the program has one) and
  that nothing more is sent, and MUST NOT say that the answer is lost or not shown. When no text arrived, the message MUST NOT speak of an answer.
  A message about the composer session's box MUST name the Session tab, because Compose with AI repeats it. When the box becomes empty, the part of
  the message that points to it MUST go in both tabs.
- **FR-007**: The program MUST NOT write the answer to any file or record by itself. Only the person's Save writes it, where they choose.
- **FR-008**: Closing the studio MUST ask about each such answer before anything is closed, unless a file that the person saved holds all of
  it. Go back MUST be the default and Escape and MUST leave everything open. When Windows ends its session nothing is asked.
- **FR-009**: Before a new request to a model in the same place (a session start or resume with a model; a plan request, a new plan request
  or a retry), the same question MUST come first when no saved file holds the answer, with the tab of the box in front. After Go back nothing
  MUST be recorded, booked or sent. When an approved plan starts the session, Go back leaves the plan approved and starts no run; the message
  names the Session tab. Otherwise the box MUST be empty when the request begins. A start that goes on without a model leaves the box alone.
- **FR-010**: Another song in the same window, another branch, Undo and Redo MUST NOT remove the answer from the box.
- **FR-011**: This feature MUST NOT send, resend, book or settle anything, and MUST NOT change the song.
- **FR-012**: Every sentence that is new or changed MUST be listed for the owner before the feature joins, those about what is stored on the
  computer apart. The user guide MUST say what the two places do with an answer that can't be stored.
- **FR-013**: Tests MUST use stand-in models only and make no outbound connection.

### Key Entities

- **Unstored answer**: the text of one answer of a run, or of the answers of one plan question, in memory only, with the place it belongs to, the
  role (composer session) and whether a real model gave it. It ends when the person deletes or discards it, or the studio closes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested failures (first answer, last answer, cut-off answer, another model's answer; plan answer, repair,
  continuation) the text that the stand-in gave can be read in the window, copied and saved without a missing character.
- **SC-002**: After such a failure 0 further requests leave, in each place.
- **SC-003**: Closing asks exactly 1 question per unsaved answer box and 0 for a saved one; Go back keeps the answer in every case.
- **SC-004**: While an answer is in a box, 0 messages, questions and dialog titles of that tab say that it is lost or not shown.
- **SC-005**: 0 files hold an answer's text that the person didn't save, checked over the song folder and the application data folder of the
  tests.

## Assumptions

- Builds on MG-4708 (the answer stays in the turn's result, and its tokens are counted), MG-4749 (the run ends), MG-4707 (saving is asked
  about before each request) and MG-5231 (the box's words for an answer that couldn't be saved). All are in 35bed319c2.
- MG-4708's narrowed scope (ruling 497) hands its T028 to this feature. MG-4708's folder isn't changed here.
- A studio window with a song folder never changes to another folder, so "the song closes" means that the studio closes (MG-4448).
- Both places belong to a song in a folder; without one the program makes no such record.

## Out of scope (found on the way, listed for the lead in research.md)

- Trying again to store the answer in the song once it can be written (as MG-4448 does for AI actions).
- A reply whose text is dropped although the song can be written: MG-5293.
- Closing the studio while a plan request of Compose with AI runs: MG-4441, amendment 001.
- Places outside a window (the command line returns the reply with the error, MG-4363).
