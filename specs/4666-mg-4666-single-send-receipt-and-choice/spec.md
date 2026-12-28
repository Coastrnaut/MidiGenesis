# Feature Specification: The person decides about a Claude API request with no known outcome

**Feature Branch**: `feat/mg-4666-single-send-receipt-and-choice` (MG-4666)

**Created**: 2026-12-27

**Status**: Draft

**Input**: MG-4666 (MONEY and LOST WORK), AC-2: "an uncertain send is offered Retry or Abandon and is never resent by itself".
Ruling 478 (28 Dec) narrows the acceptance to this: "an AI-verb request through the Claude API with no known outcome is offered Ask again or Close this record, and is never resent by itself". Rulings of 25 Dec in its ledger notes:
neither button frees the reserved amount; the status count is MG-4558's; the receipt of an AI verb is MG-4803's.

**The gap in this version** (read at 609765cd20; code places in plan.md):

- The studio names a Claude API request whose record was never closed each time the song opens (MG-4716). The person can only press OK. The notice comes back at
  every opening, for good: nothing in the product can close such a record.
- The studio has a keyed way to ask again for such a request (MG-1364), checked and tested. No window, menu or command uses it.
- A request that ended with a broken connection, a server error or Cancel has no known outcome either. The panel says "nothing is resent" and doesn't say that the request
  may have been charged, nor what the person can do.
- The guide says that such requests can be retried or abandoned. For the AI verbs that isn't true today.

## Clarifications

### Session 2026-12-27

Autonomous run: each answer is the writer's careful default, not an answer of the owner. "Ruling" marks a ruling in the ledger notes of MG-4666.

- Q: Which requests? → A: Requests of the AI verbs (Create, Ask, Section edit, Global change) through the Claude API. Other routes: see "Out of scope".
- Q: What do the two choices do? → A: "Ask again" is a new request that is linked to the old one. "Close this record" sends nothing and ends the list entry and the notice.
- Q: Does one of them free the reserved amount? → A: No (ruling). The old request stays booked at its highest possible cost. The new one is reserved on top.
- Q: And if both don't fit the cost limit? → A: The new request is refused with the reason of today, nothing is sent, and the old one stays undecided (ruling).
- Q: Does closing write anything to the budget journals? → A: No. The amount stays held there as it is, which is what the ruling asks. This replaces MG-4716's note that MG-4666
  writes a settlement.
- Q: Does the count in the status bar go down? → A: No. It counts the song's own spending record and belongs to MG-4558. The question before closing says so.
- Q: Can the studio send the same words again after a restart? → A: No. It keeps no words of a request (MG-4803 FR-008), only a fingerprint. The person writes the wish again, or uses the text that
  is still in the panel. The studio says so. Storing the words would be a privacy decision of the owner.
- Q: How is the list reached? → A: From the notice at opening ("Decide…"), from Tools > "Requests with no known outcome…", and from the panel's message after a request ended that way.
- Q: Which button do Enter and Esc press? → A: Always "Leave as it is" (ruling with MG-1318).
- Q: Can the request still be running in another window? → A: Yes, the studio can't tell. Both questions say so. An answer that comes later is stored by that window as today.
- Q: When is a request decided that was asked for again? → A: When the record of the new request is opened, in the same step. No second line is needed, so a stop between the two can't leave it
  half decided. Until now such a request stayed in the notice, marked "sent again by you" (MG-4716); from now on it is no longer named. The new one is named if it has no known outcome itself.
- Q: Does the notice at opening also name requests that ended with no known outcome and whose record was closed? → A: No, as today: the person was told when they ended. The list has them.
- Q: Can several be closed at once? → A: No. Each one is its own decision about money.
- Q: Is the list also there for a song with nothing to decide? → A: Yes, the menu entry is always there; the list then says "No requests with no known outcome."
- Q: When has an answer arrived? → A: When the record holds an `answer` line for the request (MG-5231 writes it for every text that came, also with a failure or a Cancel; MG-4803 adds what became
  of it). Such a request isn't in the list, because its text came: it is on the disk (MG-5231), or, when it could not be stored there, MG-4803 names it once as an answer with no record that it was kept. Asking again would pay twice for it.
- Q: Does it matter how the amount was booked? → A: No. A server error is booked at its reserved amount (MG-5240), a broken connection is held. Both left the studio and brought no answer and no
  usage, so both are in the list. A request that never left, a rate limit and a spending refusal are not.
- Q: Is a request of this window that is still being sent in the list? → A: No. This window knows that it is running. It appears when it ends with no known outcome.
- Q: What about requests of a new song that was never stored? → A: They can only be closed. No song is there to ask again for.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Close the record of a request (Priority: P1)

**Why this priority**: without it the person is told the same thing at every opening and can never answer.

**Independent Test**: a song whose record holds one open request. The person opens the song, presses "Decide…", closes the record, and opens the song again.

**Acceptance Scenarios**:

1. **Given** a song with one open request, **When** the song opens, **Then** the notice has the buttons "Decide…" and "OK", and Enter and Esc press "OK".
2. **Given** the list, **When** the person chooses "Close this record…" and confirms, **Then** nothing is sent, the entry is gone, and the next opening shows no notice for it.
3. **Given** the same, **When** the record is closed, **Then** the amount held against the cost limit is the same before and after.
4. **Given** the question before closing, **When** the person presses Enter or Esc, **Then** nothing is written.
5. **Given** a record that can't be written, **When** the person confirms the closing, **Then** the list says so and the entry stays.

### User Story 2 - Ask again (Priority: P1)

**Why this priority**: the work of a lost request comes back only with a new request, and only the person may decide to pay for it.

**Independent Test**: the same song with a scripted provider. The person asks again, writes the wish, sends; one request goes out and is linked to the old one.

**Acceptance Scenarios**:

1. **Given** an open request, **When** the person chooses "Ask again…" and confirms, **Then** nothing is sent yet; the AI panel is shown with a line that names the old request.
2. **Given** that line, **When** the person prepares and sends a request, **Then** it passes the preview, the consent and the cost check of today, goes out once, and names the old one in its record.
3. **Given** the prepared request, **When** it is sent, **Then** the old request is decided from the moment the new one's record is opened: it is no longer listed or named, and its amount stays held.
4. **Given** both amounts don't fit the cost limit, **When** the person sends, **Then** nothing is sent, the reason is named, and the old request is still listed.
5. **Given** the line, **When** the person presses "Don't ask again", or opens another song, **Then** the next request is an ordinary one.
6. **Given** the old request was answered, closed or asked again in another window since, **When** the person sends, **Then** it is refused with the reason and nothing is sent.

### User Story 3 - A request that just ended with no known outcome (Priority: P2)

**Why this priority**: this is the moment in which the person decides to press Send once more, today without knowing that they may pay twice.

**Independent Test**: a scripted provider that breaks the connection after the send.

**Acceptance Scenarios**:

1. **Given** a request on its way, **When** it ends with a broken connection, a server error or Cancel and no text came, **Then** the panel says that it may have been charged and offers "Decide…".
2. **Given** a request, **When** it is refused before it is sent, or meets a rate limit, **Then** nothing new is shown.
3. **Given** such an end, **When** the person opens the list from the panel, **Then** both choices work as in stories 1 and 2, also after a restart.

### User paths (B13.6)

```
PATH      studio window, offscreen: open a song folder > notice > "Decide…" > list > "Close this record…" > confirm
INPUT     a song whose record holds one open request of 0.0420 USD (written by the scripted provider and a stop after the send)
SEES      the list with the time, the model, the key's label and "0.0420 USD"; after closing "No requests with no known outcome."
STORED    one more line in the song's record of Claude API requests; budget journals byte for byte the same
KILL      stopped after the question and before the line: the notice comes again; stopped after the line: it doesn't
NOT       "Leave as it is": record byte for byte the same, and the notice comes again
TEST      test_uncertain_request_choice (new), gate tier
```
```
PATH      the same list > "Ask again…" > confirm > AI panel: wish, Prepare, Send
INPUT     the same song; scripted provider that answers once
SEES      the panel's line about the earlier request; after the answer the normal preview
STORED    link line, new open line that names the old request, its closing line; both amounts booked
KILL      stopped after the send: the new request is listed, the old one isn't; nothing goes out at the next start
NOT       without "Ask again" the same request names no earlier one
TEST      test_uncertain_request_choice (new), gate tier
```

### Edge Cases

- The record can't be read, or a line is damaged or from a newer version: the list says what the notice says today. Asking again is refused as today; closing is allowed for an entry that is shown.
- The amount of an entry isn't known: "highest possible cost unknown", never 0.
- An entry whose outcome is known but whose record wasn't closed (booked, or ended without a charge): only "Close this record…".
- A request that ended without a whole answer, but whose text came in part: not in the list. The panel names the kept text as MG-5231 says.
- Amounts held for requests that the record doesn't list (the notice gives their number): they can't be decided here, because no entry names them. The list repeats the notice's sentence.
- An old entry without a saved key: "Ask again…" isn't available, and the list says why: "This request is from an older version; write a new one instead."
- The studio is stopped, or the disk fails, after the reservation of the new request and before its record is opened: nothing was sent, but the new amount stays held, and no entry of the list names it.
  It counts too much, never too little. The list then repeats the notice's sentence about amounts without a record. Freeing such an amount is MG-5277, now part of MG-4803 (FR-016, join for gate 13, ruling 495): the next opening of a window that writes gives it back once, only when the call record is there and readable to the end with no newer line, no line names that request, no answer file of it is there, the limit lock is held and the reservation is older than every running studio; in every doubt (a missing record included) it stays booked.
- The studio stopped, or the disk failed, after the link line and before the new request's record: nothing was sent, but the key is used. The entry stays, says so, and can only be closed.
- Two windows show the same list: the second decision is refused, and the list is read again.
- The song is open read-only: closing works, because the record isn't in the song. Asking again isn't available.
- The AI panel uses another provider, or none: "Ask again…" says that the Claude API has to be chosen first. The studio changes no provider.
- A stand-in request: "test request, never charged", as in the notice.
- A window that asks no questions (tests, commands): the status line of today, no box.
- An older version of the studio reads the new line as "from a newer version" and refuses to ask again. That is the safe side.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST show a list "Requests with no known outcome" for the open song: every request that the notice of MG-4716 names, and every request that was closed as failed or
  cancelled although it had left the studio, with no `answer` line and no reported usage, if the person hasn't decided about it. How its amount was booked MUST NOT matter. A request that this
  window is still sending MUST NOT be in the list.
- **FR-002**: Each entry MUST show the time, the model, the key's label, the amount that stays held, and whether it is a stand-in. List, buttons and questions MUST
  be usable with the keyboard alone and have accessible names.
- **FR-003**: The list MUST be reachable from the notice at opening, from the Tools menu, and from the panel's message of FR-010.
- **FR-004**: "Close this record…" MUST ask first and then write one line that names the request and the decision. It MUST NOT send anything or change a budget journal.
- **FR-005**: A decided request MUST NOT be named again by the notice, the status line at opening or the list. What the cost limit counts MUST stay the same.
- **FR-006**: "Ask again…" MUST ask first, saying that the earlier request may have been charged, that the new one costs on top and that the earlier amount stays counted. After a yes it MUST NOT
  send; it prepares the panel, and the person sends there.
- **FR-007**: A request sent this way MUST pass every check of a first request (private marks, rights, consent, cost limit), MUST be sent at most once per old request and MUST name the old one in its record.
- **FR-008**: When it is refused, nothing is sent, the reason is shown, and the old request stays undecided.
- **FR-009**: Nothing may be sent, booked, settled or closed without the person's press on the named button. Enter and Esc MUST never choose "Ask again" or "Close this record".
- **FR-010**: When a request ends with no known outcome, the panel MUST say that it may have been charged and offer the list.
- **FR-011**: A decision that can't be written MUST be named, and the entry MUST stay. A decision about a request that was answered or decided meanwhile MUST be refused, and the list MUST be read again.
- **FR-012**: The line of a closing MUST hold no words of a request or answer and no path. Its time MUST be later than that of the record's last line, also when the clock was set back.
- **FR-013**: The guide MUST say what the two choices do, for which requests, and that the studio doesn't keep the words of a request.
- **FR-014**: Tests MUST use the scripted provider only and make no outbound connection.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-002 | `core.api_verb_route` (extended): each group; closed ones with no known outcome, one held (broken connection) and one booked (server error); one with an `answer` line; one that is on its way; a decided one | A: closed requests with no known outcome are left out |
| FR-003 | `test_uncertain_request_choice`: the list opens from the notice, from the Tools menu and from the panel's link | none: three presses, each checked |
| FR-004, FR-005 | the same: journals byte for byte, amount before and after; `test_uncertain_request_choice` | B: closing settles the amount as not sent |
| FR-006, FR-009 | `test_uncertain_request_choice`: Enter and Esc in each box; sends counted | C: "Ask again" is the default button |
| FR-007, FR-008 | the same: sent once, linked; refused at the cost limit | D: the panel sends an ordinary request; E: the old one is decided before the send |
| FR-010 | the same: broken connection, server error, Cancel; rate limit as the counter-case | F: the message is missing |
| FR-011 | `core.api_verb_route` (extended): answered meanwhile, decided twice, file not writable | G: the check under the file's lock is missing |
| FR-012 | the same: the line's fields; its time after a clock that was set back | none: compared with the contract |
| FR-013 | the guide's own check in `tests/docs` (extended): the two choices, which requests, no words kept | none: a missing sentence turns it red |
| FR-014 | every test above uses the scripted provider; the product guard on test connections | none |
| edge case "after the reservation" | `core.api_verb_route` (extended): stopped between the reservation and the new open line: nothing sent, the amount counts, the notice gives the number of such amounts, a new start sends nothing | none: the state is made by the test |

### Key Entities

- **Request with no known outcome**: a Claude API request of an AI verb that was sent, or may have been, and of which no end is known.
- **Decision**: the person's answer to it: closed (its own line in the request's record), or asked again (the new request names the old one). One for each request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100 % of the tested cases a decided request isn't named again after a restart.
- **SC-002**: In 100 % of the tested cases the amount counted against the cost limit is the same before and after closing.
- **SC-003**: 0 requests go out without a press on "Ask again…", its yes, and "Send"; 1 goes out with them.
- **SC-004**: 0 of the tested keys Enter and Esc decide anything.
- **SC-005**: From the notice a person closes a record in 3 presses.

## Assumptions

- MG-4716, MG-4776 and MG-5240 are in the version this starts from. MG-5231 comes first, then MG-4803: MG-5231 writes the `answer` line that says that an answer came, MG-4803 what became of it.
- New texts for the person are defaults for the owner to confirm; they are in contracts/choice.md.
- MG-4666's name in the ledger is wider than this specification; the rest is below.

### Out of scope

| Part of the ledger entry | Where it goes |
|---|---|
| AC-1, the receipt of an AI verb | MG-5231 (the answer's file and its fingerprint) with MG-4803 (what became of it) |
| the count in the status bar (MG-2451) | MG-4558, which isn't finished |
| requests of the AI verbs through Claude Code with no known outcome | no choice here. MG-5228 records them and names them at opening; "Ask again" and "Close this record" for them are MG-5272 |
| AC-3: a failed call record stops further sends, on both routes (ruling 479); a Claude Code request that is under way leaves a record | MG-5228 |
| AC-4: a dry run takes no lock and reads no key ring (MG-1078) | MG-5229 |
| an amount that is held for a request of which no record was opened | MG-5277, in MG-4803's spec (FR-016); see Edge Cases |
| the request journal of role tasks: receipt, Send, Retry, Abandon, alternate answer (MG-339, MG-341, MG-2986; that part of MG-558, MG-559) | MG-5230 |
| the answer of an AI verb through the Claude API is stored before it is used (ruling "every paid route names where its answer is stored") | MG-5231 |
| functions without a caller and records (MG-682, MG-1211, MG-3592, MG-3662, MG-4048) | MG-5232 |
| revisions (MG-4568), tool loops ("Answer lost"), factory songs (rerun question), batches | have their own question today |
