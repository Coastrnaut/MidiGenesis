# Feature Specification: Regenerate, Vary and Revise reach the connected model

**Feature Branch**: `feat/mg-4443-actions-reach-the-model`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4443: "Regenerate, Vary and Revise on a selection (MG-594) with a connected model probably never send in the real program", because the
request is made on the window's thread and the studio's transport refuses it there (`net.ui_thread`). "The request runs off the window's thread, progress
and Cancel in the window, one request per press, no resend, the rights question (MG-4036) and private marks stay before the send, a late answer is stored
or asked about, closing asks as MG-4441's rule says." Read by two people in the code, not reproduced when this was written; the first test proves or
disproves it.

## Words

- **AI action**: Regenerate, Vary or Revise on a selection, a section or a track (MG-594), started in its own window with **Create candidate**.
- **Action window**: that window. It shows a preview first.
- **Alternative**: one answer of the model. Vary asks for 1 to 8; each is a request of its own. Regenerate and Revise ask for one.
- **Paid request**: a request to a real AI, to Claude or to a local model. A stand-in model is not one.
- **Stop**: to end the request that is under way and send none of the remaining ones.

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the recommended default (lead standing rule); all are reversible.

- Q: Can the person use the rest of the studio while an action asks the model? → A: Yes. An answer can take minutes, and the action window is not
  modal today either. Only this action's own fields are off.
- Q: What if "Compose with AI" and an action ask the same model at the same time? → A: One waits until the other has its answer. They share one connection
  with one record of requests and cost. Cancel in one of them never ends the request of the other.
- Q: Cancel is pressed, and the answer arrives all the same. → A: It has been paid for, so it is stored like any other. Only the remaining alternatives are
  not sent.
- Q: Does Cancel ask first? → A: No, as in the composer session. Closing asks, because the person may not know that a request is running.
- Q: What does closing do when only a stand-in is asked? → A: No question, as in MG-4441. The window closes when the stand-in has stopped.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An AI action reaches the connected model (Priority: P1)

A person has connected Claude or a local model, marks some notes, opens Vary, reads the preview and presses Create candidate. In the program the request is
refused before it leaves, and the window says that no candidate was stored. With this feature the model is asked, and its answers wait in Approvals.

**Why this priority**: it is a main function of the studio, and with a connected model it never works.

**Independent Test**: start the studio's window as the program does, connect a local stand-in server, and press Create candidate in each of the three actions.

**Acceptance Scenarios**:

1. **Given** the studio as the program starts it and a connected model, **When** the person presses Create candidate for Regenerate, Vary or Revise, **Then** the
   model gets the request, and each good answer waits in Approvals.
2. **Given** Vary with three alternatives, **When** the person presses Create candidate once, **Then** the model gets three requests, one after the other, and
   each good answer is stored before the next request is sent.
3. **Given** a failed answer, **When** the action ends, **Then** the reason is shown, the answers stored before it stay, and nothing is sent again.

---

### User Story 2 - The person sees that the model works, and can stop it (Priority: P1)

An answer can take minutes. The action window says that the model is working, which alternative it makes and for how long, and offers Cancel. The rest of the
studio stays usable.

**Why this priority**: without it the window looks dead while money is spent.

**Independent Test**: hold the answer of the stand-in back, read the window, use the studio, and press Cancel.

**Acceptance Scenarios**:

1. **Given** a request is under way, **When** the person looks at the action window, **Then** it names the alternative ("1 of 3") and the time so far, Cancel can be
   pressed, and Create candidate and the fields can't be used.
2. **Given** a request is under way, **When** the person presses Create candidate again by mouse, key or shortcut, **Then** nothing further is sent.
3. **Given** the second of three requests is under way, **When** the person presses Cancel, **Then** the request is ended, the third is not sent, the first
   answer stays in Approvals, and the window says so.
4. **Given** a request is under way, **When** the person edits the song or plays it, **Then** this works, and the answer is still stored for the version it was
   made for.
5. **Given** a request of one action is under way, **When** the person presses Create candidate for a model in another action window, **Then** nothing is sent
   and the window says that an AI action is running.

---

### User Story 3 - Closing doesn't lose a paid answer (Priority: P1)

The person closes the action window or the studio while the model works. The studio asks first, in the words that it uses for the other AI requests.

**Why this priority**: the person has paid for the answer.

**Independent Test**: hold the answer back, close the action window and then the studio, answer the question each way, and open the song again.

**Acceptance Scenarios**:

1. **Given** a paid request is under way, **When** the person closes the action window or presses Escape there, **Then** the question "The AI is still working" comes;
   "Keep the window open" and Escape leave the request running, and its answer is stored as always.
2. **Given** a paid request is under way, **When** the person closes the studio, **Then** the same question comes, once, also when the composer session runs too.
3. **Given** that question, **When** the person chooses "Stop the request and close", **Then** the request is ended, nothing more is sent, and the window that
   was being closed closes by itself when the action has ended.
4. **Given** an answer arrives before the request has stopped, **When** the person opens the song again, **Then** the answer waits in Approvals.
5. **Given** an answer arrives after Stop and can't be stored, **When** the action has ended, **Then** the window stays open and says so.

---

### User Story 4 - What is asked and removed before a send stays so (Priority: P1)

**Why this priority**: the repair opens a way to the network that was shut until now.

**Independent Test**: refuse the consent question; and compare the request at the stand-in with the preview.

**Acceptance Scenarios**:

1. **Given** the network use is not allowed yet, or the song was imported and its rights aren't confirmed, **When** the person presses Create candidate, **Then** the
   question comes before anything is sent, and after No nothing is sent.
2. **Given** private marks and hidden names in the song, **When** the request is sent, **Then** it holds what the studio's privacy rules allow and no more, as in every other
   AI request.
3. **Given** the network is switched to Offline between two alternatives, **When** the next one would be sent, **Then** it is not sent.

### Edge Cases

- The offline engine: as before, without progress and question.
- "Compose with AI" asks the same model: the action's request waits for its turn. Cancel while it waits sends nothing.
- The answer arrives while a question is open: it is stored when the question has been answered.
- The action window is closed a second time while the request is being stopped: no second question. Two checks give this: the window remembers that it closes when
  the action has ended, and a request that is being stopped no longer counts as a running paid request. The first is redundant (`closesWhenEnded_`,
  `ContextActionDialog::reject`), so no test can catch its removal alone; a test catches the removal of the second (Close after **Cancel request**, ac15).
- The song can't be written when an answer arrives: as MG-4400 says; nothing more is sent.
- The person changes the notes or takes another branch meanwhile: the candidate belongs to the version of the preview, and Approvals treats it like any other
  candidate made for an older version.
- The model asked is a stand-in: closing asks nothing, but still waits until it has stopped.
- The computer shuts down: as today; answers stored before stay.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In the program, Create candidate with a connected model MUST send the request to that model, for Regenerate, Vary and Revise, with Claude and with a local model.
- **FR-002**: The window MUST stay usable while the model answers: the request MUST NOT run on the thread that draws the window.
- **FR-003**: One press of Create candidate MUST send at most as many requests as alternatives were chosen, one after the other. Nothing MUST be sent again by itself.
- **FR-004**: Each good answer MUST be stored before the next request is sent, as MG-4048 says. What MG-4131 and MG-4400 say about refused answers and answers that can't
  be stored MUST stay true.
- **FR-005**: While a request is under way the action window MUST name the alternative that is being made and how many there are, show the time, and offer Cancel. Its other
  controls that would change or start the action MUST be off.
- **FR-006**: Cancel MUST end the request under way and send no further one. Answers stored before MUST stay. An answer that has arrived MUST be stored. The window MUST say
  how many are stored and that the person cancelled.
- **FR-007**: While one action asks a model, another action window MUST NOT send, and MUST say why.
- **FR-008**: Closing the action window while a paid request is under way MUST ask with the title, text and buttons of MG-4399's question. The default and Escape MUST keep it open.
- **FR-009**: Closing the studio while a paid request of an AI action is under way MUST ask the same question, once for this and the other requests of that question.
- **FR-010**: After "Stop the request and close", the window MUST close by itself when the action has ended. When an answer could not be stored it MUST stay open and say so.
- **FR-011**: Consent, the rights question for imported songs (MG-4036), the privacy rules, the limits on cost, the network settings and the account check MUST act before each send
  as before. After a No nothing MUST be sent.
- **FR-012**: No request MUST go to another provider or fall back to the offline engine by itself.
- **FR-013**: The actions and "Compose with AI", which use one connection, MUST ask one after the other. Cancel or Stop in one MUST NOT end the request of the
  other.
- **FR-014**: The user guide MUST say that an AI action shows its progress, can be cancelled, and is asked about when its window or the studio is closed.
- **FR-015**: Every other place of the studio that sends a provider request MUST be checked for the same fault, and the result named in research.md.

### Key Entities

- **Running action**: the action window, the alternative under way, and whether the person has asked to stop it. It exists in memory only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the studio started as the program starts it, 3 of 3 actions reach the stand-in and store their answer. Before: 0 of 3, if the fault is real.
- **SC-002**: Vary with 3 alternatives: 3 requests for 1 press, also when Create candidate is pressed again meanwhile; 0 requests after Cancel or Stop.
- **SC-003**: Of the answers that arrive before the request has stopped, 0 are lost while the song can be written.
- **SC-004**: 1 question for each closing with a paid request under way; 0 for a stand-in, for the offline engine and with nothing running.
- **SC-005**: Each planted fault named in quickstart.md makes the test named beside it fail.

## Assumptions

- MG-4399 and MG-4400 (branch `fix/studio-kept-answers`) are the base. MG-4441 changes the studio's closing question on its own branch; this feature uses its words and changes none.
- The rights question of MG-4036 comes in the action window before the action starts, so this feature leaves its place as it is.
- An answer that can't be stored is told to the person and not kept, as MG-4400 has it.
- Public page: `docs/guides/ai-composer.md` names these actions; it changes with this feature.
- Not in this feature: the revision request (MG-505), which nothing connects to an AI yet.
