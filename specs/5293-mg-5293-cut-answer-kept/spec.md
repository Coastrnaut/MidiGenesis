# Feature Specification: The words of a cut-off or failed AI answer are kept and shown, not only its failure code

**Feature Branch**: `feat/mg-5292-paid-answer-shown` (ledger id MG-5293, spec folder `specs/5293-mg-5293-cut-answer-kept`)

**Created**: 2026-12-28

**Status**: Draft

**Input**: MG-5293 (LOST PAID WORK), reserved 2026-12-28: "a cut-off or failed reply that brought text: a plan's or a role's words are kept
and shown, not only the failure code." It touches the same places as MG-5292 and is built after it on the same branch.
Widened the same day after the outside reading of MG-5292 (`closeout/converge-5292-g15.md`, section 2) to four ways: a cut-off or broken plan
reply; a role's failed reply, also one that broke off on the network after a resume; a plan reply without an "MGL 1" line or over 64 KiB; and
another model's plan of which only the beginning is kept.

## Background (facts at 35bed319c2)

- **Compose with AI.** When a plan stops at the output limit, when the model declines, or when the connection breaks after a part of the plan,
  the attempt ends as "the plan request failed" with a code. (The plan service can ask once for the rest of a cut-off plan; the window doesn't
  switch that on, and this feature doesn't either: it would be one more paid request.) The song keeps the code and, for a cut plan, a checksum. The text is dropped, although the song can be written.
- A plan that arrived whole and was refused is kept: "Show refused plan" shows it, and the person can repair it without a new request
  (MG-624). So is a plan of another model (MG-4969).
- Two whole plan replies are dropped all the same: one without a line "MGL 1" (for example a question or an explanation) and one larger than
  64 KiB. The window says "The reply held no MGL text to keep". Of another model's plan larger than 64 KiB only the beginning is kept.
- A plan can need a repair. When the answer to the repair request fails, the attempt ends as failed, and the first plan, which arrived whole, can't
  be opened any more.
- **The composer session.** When a role's answer is cut off, declined, refused by the safety checks, or can't be read, or the connection
  breaks after a part of it, the offline engine does the role and the log names a code. The text isn't shown anywhere.
- In a run that can be resumed, the song's record holds each answer that ended normally or at the limit, with its text. The studio has no way
  to show it. Of an answer that broke off or failed, the record holds the code only. In a resumed run an answer that broke off on the network gets no
  record at all, so that the request stays open; its text is gone without a word.
- **Before that, some words are dropped where the program reads a provider's reply**, so that nobody after it can show them: Claude declined after some
  words; an answer was cut off inside a tool call (the likely cut for a role with tools); a tool call isn't valid; the tool calls of an answer
  that a safety check refused or that another model gave.
- **The safety checks** for size, hidden characters and instruction text run on whole answers only. A part that broke off has not passed them.
- **Elsewhere this is done**: the AI verbs panel and New song (MG-4260), Generate > Compose (MG-4802), the command line (MG-4205).
  For the AI actions Vary, Regenerate and Revise it is MG-4273, still open.

## Clarifications

### Session 2026-12-28

Autonomous run: each answer is the writer's careful default (lead decision, reversible), not an answer of the owner.

- Q: Where are a plan's words kept? → A: In the song, as a refused plan is kept today: a local draft that "Show refused plan" opens and that a
  portable archive leaves out. No new kind of record.
- Q: Are a role's words written to the song as well? → A: No. The program tells the person today that the song keeps the notes and the reason of a
  refused answer, never its words (MG-4131, MG-4969). They are kept in the window until the person saves or drops them, with the question of
  MG-5292. Writing them to the song would be a new privacy decision for the owner.
- Q: Does an answer that came whole but can't be read count? → A: Yes. For a role the run drops it at the same point and names only a code. A plan reply
  without a line "MGL 1" is kept whole, like another model's reply without one today (MG-4969).
- Q: May the person repair a cut-off plan? → A: Yes, through the same "Check again" as a refused plan. The text comes from the model and the
  person completes it, so the plan is marked as repaired by the person, as today.
- Q: The raw reply of a server that isn't an answer (for example a page with an error)? → A: Shown in the box only, never kept in the song: nobody
  knows what it holds.
- Q: May the song keep more than 64 KiB of a plan? → A: No. MG-624's bound stays: the song keeps the beginning, and the box shows the whole text,
  which is then only in the window.
- Q: Two answers of one question can't be used (a first plan and a failed repair). Which one is kept? → A: One text per question, as today: the first
  plan, when it arrived whole and the second answer holds no plan that can be kept (it failed, was cut off, has no line "MGL 1" or is over
  64 KiB); else what came last. Any other text that the song doesn't hold is in the box.
- Q: May the part of an answer that broke off be stored, although the safety checks run on whole answers only? → A: Only when the same checks run on the
  part, joined as it would be stored, and pass (ruling 501 of the lead). Otherwise it is only shown.
- Q: Does this change the command line? → A: No. It returns such a reply in its result and says that the song doesn't keep it (MG-4131, MG-4205,
  MG-4363). Only the studio window asks for the text to be kept.
- Q: What about a first reply without a plan when the repair then brings a good plan? → A: Nothing is shown: the question was answered. The words of the
  first reply are dropped, as today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan that was cut off can be read and repaired (Priority: P1)

The person asks for a plan in Compose with AI. The answer stops in the middle. The person opens what came, completes it by hand or copies it,
and doesn't pay for it twice.

**Why this priority**: a plan is often the largest single answer of a song, and most of it had arrived.

**Independent Test**: ask for a plan with a stand-in model whose answer stops at the limit, press "Show refused plan", and compare the text.

**Acceptance Scenarios**:

1. **Given** a plan answer that stopped at the output limit, **When** the attempt ends, **Then** the tab says that the request failed and that its
   text is kept, and "Show refused plan" shows the text that came.
2. **Given** a plan that arrived whole and wasn't valid, **When** the answer to the repair request has no line "MGL 1" or is larger than 64 KiB, **Then**
   the first plan stays the kept text, and the box in the tab shows the second answer.
3. **Given** a connection that breaks after a part of the plan, **When** the attempt ends, **Then** that part is kept and shown the same way.
4. **Given** such a kept text, **When** the person completes it and presses "Check again", **Then** it is checked without a request, and a good
   plan goes to the review as a repaired one does today.
5. **Given** such a kept text, **When** the song is opened again, **Then** the tab says that the text is kept, and it can be opened.
6. **Given** a request that failed without text, **When** the attempt ends, **Then** everything is as today.
7. **Given** a plan that arrived whole and wasn't valid, **When** the repair request fails, is cut off or isn't sent, **Then** that plan is kept and
   "Show refused plan" shows it.
8. **Given** a first reply without a line "MGL 1" and no better second one, **When** the attempt ends as refused, **Then** the whole reply is kept, and "Show refused plan" shows it with
   the reason.
9. **Given** a plan reply larger than 64 KiB, also of another model, **When** the attempt ends, **Then** its beginning is kept, the message says so, and
   the box in the tab shows all of it.

---

### User Story 2 - A role's answer that couldn't be used is shown (Priority: P1)

A paid composer session ends. One role's answer was cut off, so the offline engine did that role. The person reads the answer in the Session tab,
copies it or saves it.

**Why this priority**: the person paid for the answer and sees only a code.

**Independent Test**: run a session with a stand-in model that cuts off one role's answer, and read the Session tab.

**Acceptance Scenarios**:

1. **Given** a role's answer that was cut off, declined, or broke off after a part, **When** the run ends, **Then** the Session tab shows the text
   that came, in the answer box, with the role's name, and says that it wasn't used.
2. **Given** two such answers in one run, **When** the run ends, **Then** both are shown, each under the name of its role.
3. **Given** a run in which every answer was used, **When** it ends, **Then** no box appears.
4. **Given** a resumed run in which a role's answer broke off on the network, **When** the run stops there, **Then** the part that came is shown, and
   the request stays open as today.
5. **Given** such an answer in the box that isn't saved, **When** the person closes the studio or starts the next session with a model,
   **Then** the question of MG-5292 comes first.

---

### User Story 3 - What a safety check refused is shown and written nowhere (Priority: P2)

A safety check refuses an answer that the person paid for. The person can read it in the tab, and no file of the song holds it.

**Why this priority**: rare; the rule of MG-4612 must hold in the new paths.

**Independent Test**: let a stand-in give an answer that the outermost checks refuse, for a plan and for a role, and search the song's files.

**Acceptance Scenarios**:

1. **Given** a plan answer that a safety check refused, **When** the attempt ends, **Then** the Compose with AI tab shows its text in the answer
   box, which says that it is only in this window, and no file of the song holds it.
2. **Given** a role's answer that a safety check refused, **When** the run ends, **Then** the same holds in the Session tab.
3. **Given** a plan that broke off and whose part the checks refuse, **When** the attempt ends, **Then** the part is only shown, and no file of the song
   holds it.

### Edge Cases

- The song can't store the failed plan: MG-5292's rule holds. The text is in the answer box.
- The person presses Cancel, the song gets a lock, or saving is paused between two requests of one plan: what had come is kept the same way.
  Nothing more is sent.
- The person cancels while a role's answer comes in: what came is shown.
- Another model gave a role's answer: it is shown. Its notes can also stand under "Refused AI answers", as today.
- After "Continue offline" or a new plan request, "Show refused plan" opens the newest attempt only, as today. An older kept text stays in the song.
- The program doesn't switch on the continuation of a cut-off plan (MG-1128). Whoever switches it on must first check the joined text of the parts
  as a single part is checked, before a repair is recorded and before the plan is accepted.
- An answer without words but with tool calls: the calls are shown with name and content (MG-5292 FR-005).
- An answer without any words, or with private reasoning only: nothing is shown; the message and the code stay as today, for a plan and for a role.
- A role that uses tools fails after some rounds: only the last answer is shown, the one that couldn't be used. The changes from the rounds before are
  in the list, as today.
- A role stops because its calls are used up: its last answer was used, so nothing is shown.
- A person's repair of a kept failed plan that isn't valid yet: the edited text is kept with its reasons, as for a refused plan; the attempt stays failed.
- The same role answers twice in a run (once cut off, then well): the cut-off one is shown.
- A role's cut-off answer that the run gets back from the song's record after Resume: it is shown again. Nothing is sent for it. For such an answer
  the box doesn't say that it is only in the window: the song's record holds it, but only the box can show it.
- A portable archive: it leaves the plan's text out and lists it, as for refused plans.
- A song written by this version and opened in an older one: the older one shows the failed attempt as before and ignores the text.
- Free local models: the same as for paid ones.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a plan attempt of the studio window ends as failed and text of the plan had come, the song MUST keep that text with the attempt, in
  one save, under the rules of refused plans (local draft, left out of a portable archive, at most 64 KiB). The parts of one cut-off answer MUST be
  joined in order, unchanged, where the plan service has more than one. When a plan had arrived whole before the failure, that plan MUST be the kept text.
- **FR-001a**: A refused reply without a line "MGL 1" MUST be kept whole under the same rules; of a reply over 64 KiB the beginning MUST be kept.
  When a whole plan came before it, that plan stays the kept text, and the second reply is in the box. FR-007 comes first: an answer that the
  checks refuse, also for its size over 256 KiB, is only shown.
- **FR-001b**: Text of an attempt without a usable plan that the song doesn't hold, or holds only in part, MUST be shown whole in MG-5292's answer box in
  the Compose with AI tab.
- **FR-002**: "Show refused plan" MUST open such a text, show the failure's kind and code as the reason, and let the person check a completed text
  without a request, as for a refused plan.
- **FR-003**: The message of the tab, also after the song is opened again, MUST say that the text is kept and where, and when only its beginning is, or
  when it is the plan that came before a repair.
- **FR-004**: The attempt's outcome and its failure codes MUST stay as they are (MG-1128): a cut-off plan is no refused plan in the record, in
  counts or in the command line's result. The command line MUST behave as before: its records and its result don't change.
- **FR-005**: When a role's answer brought text and the run didn't use it because it was cut off, declined, refused by a check, failed after a part
  (also on the network in a resumed run), or couldn't be read, also when the person cancelled while it came, when it was cut off inside a tool
  call, and when another model gave it, the Session tab MUST show the text in MG-5292's answer box when the run has ended, under the role's name.
  The same answer MUST appear once, also when MG-5292 shows it because the song took no record of it.
- **FR-006**: The words of a role's answer MUST NOT be written to the song or to a file by this feature. When the song's record of the run holds
  them already, the box MUST say so.
- **FR-007**: The text of an answer that a safety check refused, and a raw reply that wasn't an answer at all, MUST be shown in the box of its
  tab only and never be written by the program. The part of a broken-off, cut-off or declined answer MUST go through the same checks for size,
  hidden characters and instruction text before the song keeps it; when they refuse it, it is only shown.
- **FR-007a**: Every reply that brought words or a tool call MUST reach the parts of the program that show or keep it with those words, also where
  the reader of a provider's reply refuses the answer as a whole.
- **FR-008**: The box, its words, its question before closing and before the next request MUST be those of MG-5292. The one exception is the
  question about an answer that the song's record of the run holds (U11).
- **FR-009**: The model's private reasoning MUST NOT be shown or kept. (A server's raw reply is shown as it came, as today; it is never kept.)
- **FR-010**: This feature MUST NOT send, resend, book or settle anything. What is counted and charged MUST stay the same.
- **FR-011**: Which answers are used MUST NOT change: a cut-off or failed answer never becomes a plan, a change or a candidate by itself.
- **FR-012**: Every new sentence MUST be listed for the owner before the feature joins, those about what is stored on the computer apart. The user
  guide MUST name cut-off plans and replies without a plan where it names refused plans.
- **FR-013**: Tests MUST use stand-in models only and make no outbound connection.

### Key Entities

- **Kept failed plan**: a plan attempt with the state "failed", its code, and the text that came. Lives as long as a refused plan.
- **Unused role answer**: text of an answer that the run didn't use, with its role. In memory only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested cases (cut off, connection broken after a part, declined after some words, repair failed or
  without a plan, no line "MGL 1"; joined parts at the plan service) the text that the stand-in gave can be opened from the tab without a missing character, also after the song was opened
  again. For a reply over 64 KiB that holds for its beginning, and the box holds all of it until it is dropped.
- **SC-002**: In 100% of the tested role cases (cut off, declined, broken after a part, refused by a check, unreadable) the text can be read,
  copied and saved in the Session tab.
- **SC-003**: 0 files hold the text of an answer that a safety check refused, or words of a role's answer that weren't there before this feature.
- **SC-004**: 0 further requests, and the same counts and charges as before, in every tested case.
- **SC-005**: Every failure code of a plan attempt is the same as before this feature.

## Assumptions

- Built after MG-5292: the box in both tabs, its questions, and the way an answer's text is made are there.
- MG-624's rules for refused plans hold (size, archive, repair by the person only). MG-624's and MG-1128's folders are passed and aren't changed.
- MG-4612 decides what a safety check refused. MG-4969 keeps another model's plan as today: also in place of a whole first plan, and without a
  check of its text (named for the lead; not changed here).

## Out of scope

- AI actions on a selection (MG-4273) and the revision request.
- A way to show whole answers from the song's record of a run.
- A broken or unreadable reply of a local or compatible server that gives the program no text at all: nothing of it can be shown.
- Asking the model for the rest of a cut-off plan in the window (a further paid request, needs its own id). Asking again for a cut-off answer, raising the output limit, or using a part of an answer automatically.
- The command line: it shows such an answer already (MG-4205, MG-4363).
- The words around a plan in a refused reply that has a line "MGL 1": only the plan is kept, as today (MG-624).
- Answers from the earlier rounds of a role with tools.
