# Feature Specification: Enter and Escape never spend, delete, stop paid work or give consent

**Feature Branch**: `feat/mg-4864-safe-questions` (ledger id MG-4864, spec folder `specs/4864-mg-4864-safe-questions`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4864, ruling 299. Evidence: sweep AA (AA-2, AA-3, AA-5, AA-6, AA-7, AA-11) and sweep W (W-1 to W-6), both read at
143b9de2cf and not run.

## Background (read at 5403759da5)

- "Answer lost", "Send a repair request?", "Remove candidates", "Delete this request?" and "A factory run is going" name no
  preset answer. By Qt's rules the answer that sends, deletes or stops is then the one that Enter gives. Sweep AA derived this
  and did not run it; this feature's test settles it for each box.
- The Delete key in the Claude keys window removes the selected key and its stored secret without a question.
- A held Alt+R in the approval inbox can reject one waiting item after another.
- The question about an imported song (three places), the offer to use Claude after a local failure, both paid consent boxes, the
  three places that open the consent dialog, and the question at closing during a factory run have a harmless preset or a harmless
  Escape in the code, but no test answers the real question. A wrong answer there would go unseen.
- The test "no cost is booked for a private song" counts a kind of record that the program does not write.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with the recommended option (reversible, for the lead to see).

- Q: Which question boxes does the test open, and which does it only list? → A: It opens each one that can send, spend, allow, delete a paid or irreplaceable thing, or stop paid work, unless another test already answers the real box; the row then names that test. The others are on the list as "source only" with the reason, and their preset and Escape answer are read from the source.
- Q: May Enter act in a question whose first answer keeps the person's work (save, retry, recover)? → A: Yes. The row gives the reason, and Escape changes nothing.
- Q: Does the Remove button of the keys window ask too, or only the Delete key? → A: Both ask; the button and the key are one command.
- Q: Which decision keys must not repeat while held? → A: All decision keys of the approval inbox and of the candidate decisions, so that no later key is forgotten.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A key pressed by habit costs nothing and gives no consent (Priority: P1)

A person who presses Enter or Escape at a question about a paid request, a consent or an imported song sends nothing.

**Why this priority**: money and consent; the send cannot be taken back.

**Independent Test**: open each real question over a stand-in that counts as paid, and answer with Enter, Escape, No and Yes.

**Acceptance Scenarios**:

1. **Given** the question about an imported song (AI panel, composer session or AI action), **When** the person presses Enter,
   Escape or No, **Then** 0 requests go out and no Yes is stored; **When** they choose Yes, **Then** the request goes out.
2. **Given** a model on this computer that failed and a Claude consent stored earlier, **When** the person presses Enter, Escape
   or No at the offer, **Then** Claude gets 0 requests; **When** Yes, **Then** exactly 1.
3. **Given** a song without consent, **When** the person presses Enter, Escape or the refusing answer at the Claude API or the
   Claude Code question, **Then** 0 requests or program starts and no stored consent.
4. **Given** any of the three places that open the consent dialog, **When** the person presses Enter, Escape or "Do not allow",
   **Then** nothing is allowed; **When** "Allow", **Then** the session is allowed.
5. **Given** an answer that was lost, **When** the person presses Enter or Escape, **Then** nothing is sent and the turn stays
   undecided.
6. **Given** a song with chart errors after a paid Write, **When** the person presses Enter, Escape or No at the repair question,
   **Then** the count of requests does not rise; **When** Yes, **Then** it rises by exactly 1.
7. **Given** an uncertain factory cell, **When** the person presses Enter, Escape or No, **Then** no new attempt exists.
8. **Given** the factory's Ask window with a plan of five songs, **When** the person presses Enter, Escape or Close, **Then** 0 songs are
   sent and no approval is stored; **When** Approve, **Then** the 4 pilot songs are sent, and the fifth only after Release.
9. **Given** a saved run with open tasks, **When** the person presses Enter, Escape or "Not now" at the resume choice, **Then** no task
   may start; **When** Resume, **Then** the run goes on.
10. **Given** a model found on this computer, **When** the person presses Enter, Escape or Cancel at the offer, **Then** neither the model
    nor a network mode is stored; **When** they choose the model, **Then** both are.
11. **Given** Regenerate, Vary or Revise with a connected model, **When** the person presses Enter in any field, **Then** 0 requests
    go out; **When** they press "Create candidate", **Then** the request goes out.
12. **Given** the New song with AI window with a prepared request in both parts and consent given, **When** the person presses Enter in any
    field, on "Send" or on "Send once", **Then** 0 requests go out; **When** they press the space key on "Send", **Then** exactly 1 does.
13. **Given** Generate > Compose with the plan of the connected Claude ticked and consent given for good, **When** the person presses Enter
    in any field or on OK, **Then** the window stays and 0 requests go out; **When** they press the space key on OK, **Then** the plan is requested.
14. **Given** the window before a Claude Code send, **When** the person presses Enter in any field or on Send, **Then** Claude Code isn't started.
15. **Given** the AI page of the settings, **When** the person presses Enter in a field or on a button, **Then** no button is pressed.
16. **Given** the Extensions window, **When** the person presses Enter in the table or on a button, **Then** no extension is turned on or off.

---

### User Story 2 - A key pressed by habit deletes and stops nothing (Priority: P1)

**Why this priority**: removed candidates, erased words, a removed key and a stopped paid run cannot be brought back.

**Independent Test**: open each real question and answer with Enter, Escape, No and Yes; look at what is stored afterwards.

**Acceptance Scenarios**:

1. **Given** chosen candidates, **When** the person presses Enter, Escape or No, **Then** every candidate is still there.
2. **Given** a request in the history, **When** the person presses Enter, Escape or No, **Then** its words are still there.
3. **Given** a selected Claude key, **When** the person presses Delete and then Enter or Escape, **Then** the key and its secret
   are still there; **When** they choose "Remove the key", **Then** both are gone.
4. **Given** a factory run of three songs that is sending the first, **When** the person closes the window and presses Enter,
   Escape or No, **Then** the window stays and the run goes on; **When** Yes, **Then** songs 2 and 3 are never started and the
   window closes after song 1.
5. **Given** three waiting items in the approval inbox, **When** the person holds the reject key, **Then** exactly one is rejected.

---

### User Story 3 - A new question cannot slip in unseen (Priority: P2)

**Why this priority**: the rule must also hold for questions that are written later.

**Independent Test**: the test's list is compared with the questions in the program's source.

**Acceptance Scenarios**:

1. **Given** a question box in the program that the list does not name, **When** the test runs, **Then** it fails and prints the
   row to add.
2. **Given** a listed question whose preset answer in the source is not the harmless one named in the list, **When** the test runs,
   **Then** it fails.
3. **Given** a listed question that no longer exists, **When** the test runs, **Then** it fails.
4. **Given** a song marked private whose AI request is refused, **When** the booked requests are counted, **Then** the count is 0,
   and the same count rises for the same song without the mark.

### Edge Cases

- The question's own window is gone while it is open (the repair question has no parent): the answer counts as No, as today.
- A question where Enter keeps work (save, retry the save, recover, put edits back, start in a new song): Enter may do that. The
  list names each with its reason. Escape changes nothing there.
- A question with more than two answers: every answer other than the harmless one needs a deliberate choice.
- Holding the approve key: one decision for one press, as for reject.
- A finding of the sweeps that turns out harmless on the real box is reported as such; its preset is named in the code all the same.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preset answer of every question that can send, spend, give consent, delete, or stop paid work MUST be the answer
  that does none of these, and Escape and the close button MUST give that same answer.
- **FR-002**: "Answer lost" MUST preset Cancel, "Send a repair request?" No, "Remove candidates" No, "Delete this request?" No,
  "A factory run is going" No.
- **FR-003**: Removing a Claude key in the keys window, by key or by button, MUST ask first, name the key's label and preset
  "Keep the key".
- **FR-004**: Decision keys of the approval inbox and of the candidate decisions MUST NOT repeat while held.
- **FR-005**: The questions "Start a new composer session", "Restore version", "Promote candidate", "Replace the brief?" and
  "Delete composition" MUST preset No.
- **FR-006**: The test `test_safe_questions` MUST open the real question of each scenario in User Stories 1 and 2 with no injected
  answer, press Enter, Escape, the close button, the refusing answer and the accepting answer, and count requests at a stand-in that counts as paid.
- **FR-007**: The same test MUST hold a list of every question box in the program: its file, its title, its harmless answer or the
  reason why Enter may act, and whether the test opens it. It MUST fail for a box that is missing from the list, for a list row
  without a box, and for a preset in the source that differs from the list.
- **FR-008**: The three places that open the consent dialog MUST hand on the dialog's own answer; the test MUST answer the real
  dialog in each place.
- **FR-009**: The private-song test MUST count the kind of record that a plan request writes and the budget attempts, and MUST show
  that the count rises for the same song without the mark.
- **FR-010**: The wording of every consent question MUST stay as it is.
- **FR-011**: No test of this feature may reach a real provider, the real key store or the person's own folders.
- **FR-012**: The test MUST open the resume choice, the factory's Ask window and the offer of a model on this computer directly. The
  offer MUST preset Cancel.
- **FR-013**: No button that starts a request MUST be preset in the AI panel, the brief part, or Regenerate, Vary and Revise; Enter in a
  field or on that button MUST start nothing, also when consent was given earlier. "Create candidate" MUST say, in its tooltip and for a
  screen reader, that Space or its letter starts it and that Enter doesn't; on macOS, which has no underlined letters, it names Space only.
- **FR-014**: In Generate > Compose, while the plan is to come from an AI, Enter in a field or on OK MUST start nothing, and OK MUST say so
  as in FR-013. Without an AI, Enter composes as before.
- **FR-015**: In the settings window, Enter in a field MUST press no button, and no button of the AI page MUST answer to Enter.
- **FR-016**: The same test MUST hold a list of every window of the program that is a dialog, with the test that presses Enter in it or the
  reason why Enter is harmless there. It MUST fail for a dialog without a row and for a row without a dialog.
- **FR-017**: In the Extensions window no button MUST be preset, and Enter MUST turn no extension on or off.

### Key Entities

- **Question box**: a window that waits for an answer; it has a title, a preset answer and an answer for Escape.
- **Harmless answer**: the answer after which nothing was sent, spent, allowed, deleted, replaced or stopped.
- **List of questions**: one row for each question box in the program.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each question of User Stories 1 and 2, Enter and Escape lead to 0 requests, 0 stored consents, 0 deletions and
  0 stopped runs.
- **SC-002**: The accepting answer still does exactly what it says, once.
- **SC-003**: 100 % of the question boxes in the program are on the list.
- **SC-004**: Holding the reject key for one press and two repeats rejects 1 of 3 items.
- **SC-005**: Each acceptance point has a planted fault that turns its named test red.

## Assumptions

- "Opens every real question box" is met by answering the real box wherever it can send, spend, allow, stop paid work, or lose a paid
  answer, a stored request, a candidate or a key: here, or in the test that the row names. The remaining boxes replace or delete parts
  of a song or a local file. They are "source only": their row gives the reason, and preset and Escape answer are compared with the source.
- The list of questions holds the program's message boxes. Windows of another kind are on the list of dialogs (FR-016). Three of those
  that can lead to a send or a consent are not opened by this test: the window that connects Claude has a test of its own; the view of the
  outbound content presets "Do not send"; the handoff to another provider presets no button and sends nothing by itself.
- The description field of the start page: Enter is a new line there. Its preset "Create song" composes on this computer or, with an AI
  chosen, prepares the request and shows it; it never sends.
- The Remove button of the keys window asks too, since it does the same as the key.
- "Remove key" in the AI settings has no key of its own and needs its own button press; it stays as it is.
- In Regenerate, Vary and Revise, Enter in a field started the request before; ruling 345 ends that. The start button is used with the
  mouse, its underlined letter or the space key.
- Closing the studio while a batch of the factory's Ask window or Run page is made asks a question of its own: that is MG-4850
  (read at 4d00308c5a: `MainWindow::closeEvent` calls `mayStopBatch`, src/gui/mainwindow.cpp lines 3722 and 3619). Both answers for Enter
  and Escape are Back.
- Closing during a paid Claude Code send is MG-4936, the words about a stopped call are MG-4865; announcements and the meaning of Alt+R are MG-4866.
- The new words "Remove key", "Remove key %1 and its stored secret? Its spend stays in the ledger.", "Remove the key", "Keep the key",
  "Key %1 was not removed." and "Press Space or Alt+C to start it. Enter doesn't start it." (on macOS and in Compose: "Press Space to start it. Enter doesn't
  start it.") are defaults for the owner to see.
