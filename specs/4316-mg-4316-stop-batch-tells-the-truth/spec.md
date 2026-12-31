# Feature Specification: Stop batch says whether the provider really stopped it (MG-4316)

**Feature Branch**: `feat/mg-4316-stop-batch-truth`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "COST. Stop batch says 'was stopped' although the provider refused the cancel or could not be reached. If another usable account was chosen since, the cancel goes out with the
wrong key, and the batch may go on and be charged. On the Create page the count of requests starts again when a limit, price or setting is changed; after one request without a known price,
a cost limit set later refuses every Compose until the window is closed and does not name that reason." Ledger row MG-4316 (readers G and a084, 2026-12-23).

The batch meant here is the one of the Provider studio, group *Batch route*: several requests that Claude's API works on within 24 hours at its own pace. It is not a batch of the song factory.

**The faults as they are now** (read, not reproduced):

| Where | What happens today |
|---|---|
| the cancel, `src/qt/claude_batch.cpp:196-199` | the provider's answer, a refusal and a missing connection are all thrown away |
| the closing, `src/ai/provider/batch_send.cpp` `BatchSender::cancel` and `close` | after a cancel the batch is always closed, its record says `cancelled`, every request without a result is marked `cancelled` |
| the same place | also when the provider has accepted the stop but is still finishing what it had begun. Those answers are paid for, and nobody can collect them any more, because the batch is no longer open |
| the same place | also when the results name a request that was not sent: all results are dropped and the batch is closed |
| the message, `src/gui/provider_studio.cpp:783` | "Batch ... was stopped. ... Nothing was sent again." |
| the account, `src/gui/provider_studio.cpp:761-767` with `src/gui/panels.cpp:1353-1360` | Stop and Get results use the account that is chosen at that moment. Nothing remembers which one started the batch |
| the Create page's count, `src/gui/ai_connection.cpp:305-347` | begins at 0 with each new connection (see MG-4354) |
| the refusal, `src/gui/mainwindow.cpp:2190-2204` | an earlier request with an unknown cost makes a cost limit refuse every further request (`src/ai/keys/budget.cpp:551`); Compose then says "it could go past your cost limit" and not why |

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: When may the program say "was stopped"? → A: Only when the provider has said that the batch has ended after a stop that it accepted.
- Q: What if the provider accepted the stop and still works on requests it had begun? → A: The batch stays open as "stop accepted". The person gets the results later with *Get the batch results*;
  the program does not ask by itself.
- Q: What if the stop was refused or did not arrive? → A: The batch stays open and counts at its worst case, the message says "not stopped" with the reason and that it may go on and be charged. The person may press Stop
  again. A second stop costs nothing and sends no request.
- Q: What if it is not known whether the stop arrived (time limit, broken connection)? → A: The same, with the words "it is not known whether the stop arrived".
- Q: What if the batch had already ended before the stop? → A: Then nothing was stopped. The results are kept and shown, the record says `finished`.
- Q: Which account is used? → A: The one that sent the batch, for Stop and for Get results. If it cannot be used now, nothing is contacted and the message names it. The chosen account does not change.
- Q: Where is it remembered? → A: In the person's settings on this computer, beside the chosen account, under the batch's own key. Not in the song's folder: a song can be passed on, and an e-mail address does not belong in it.
- Q: And a batch whose account is not known (sent by an earlier version, or on another computer)? → A: The chosen account is used as today, and the message names it. If the provider does not know the
  batch there, the message says that it may belong to another account.
- Q: What if a stop of unknown arrival did arrive? → A: The provider's description of a batch says when a stop was begun. When the person asks for the results, this decides between `cancelled` and `finished`.
- Q: What is booked for requests that the provider cancelled? → A: The worst case, as today (MG-3847, FR-007), until the provider's own answer says that it was not billed (lead's decision, 2026-12-23). Today no answer says so: a result of the kind
  "canceled" names no usage and no cost. That such requests are free stands in the provider's documents only, and that is not enough. So nothing changes in the booking.
- Q: Does the program count an earlier request anew when its price becomes known later? → A: Not in this feature. It names the reason and what helps. Decided by the lead, 2026-12-23: earlier requests are never priced anew.

### Session 2026-12-31 (taken over onto today's main)

- Story 3 (FR-013) is on main since MG-4735: one sentence for every page names the limit, the reason (this model or an earlier request has no
  price) and the place of the limit. This feature adds no refusal code; the two window tests say main's words. T014 and T015 need no code.
- Story 4 (FR-014) is on main too: one count for the window since MG-4735. Here only the test on the person's way.
- The person is asked before an open batch is asked about or stopped (main's rule). The question comes only when the account of at least one
  open batch can be used; a "no" contacts nobody.
- A withdrawal of the consent ends a running stop or a running question (MG-4353). A stop that had left by then is "not known".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - "Stopped" is only said when it is true (Priority: P1)

A person has a batch with the provider and presses *Stop the batch*. They read what really happened: stopped, stop accepted and still finishing, or not stopped.

**Why this priority**: who reads "was stopped" does not look again. The batch goes on, is charged, and its answers are lost.

**Independent Test**: the Provider studio's page with a stand-in server on this computer that answers the cancel in each possible way.

**Acceptance Scenarios**:

1. **Given** an open batch, **When** the provider refuses the stop, **Then** the page says that the batch was not stopped, gives the reason and says that it may go on and be charged; the record does not say `cancelled`;
   the batch stays open and Stop and Get results stay usable.
2. **Given** the provider cannot be reached, or the network is set to Offline, **When** Stop is pressed, **Then** the same, with that reason.
3. **Given** the provider accepts the stop and has not ended the batch, **When** Stop is pressed, **Then** the page says that the stop was accepted and that the provider is finishing what it had begun; the batch stays open.
4. **Given** case 3 and the provider has ended the batch since, **When** the person presses *Get the batch results*, **Then** every answer is kept and shown, the record says `cancelled` with `answered` or
   `cancelled` for each request, and the page says "was stopped".
5. **Given** the provider accepts the stop and has ended the batch at once, **When** Stop is pressed, **Then** everything is as today.
6. **Given** the batch had ended before, **When** Stop is pressed, **Then** the results are kept and shown and the record says `finished`.

---

### User Story 2 - The stop goes to the account that started the batch (Priority: P1)

A person sent a batch with account A and then chose account B. Stop and Get results still speak for account A.

**Why this priority**: account B cannot stop the batch of account A; the batch goes on and A pays.

**Independent Test**: two invented accounts in a key file; the stand-in server notes whose key each request carries.

**Acceptance Scenarios**:

1. **Given** a batch sent with A and B chosen since, **When** Stop or Get results is pressed, **Then** only A's key is used, and B is still the chosen account.
2. **Given** the same after a restart of the studio, **Then** the same.
3. **Given** A is no longer in the key file, **When** Stop is pressed, **Then** nothing is contacted, and the page says that the batch was sent with A and what to do.
4. **Given** a batch without a known account, **When** Stop is pressed and the provider answers that it does not know the batch, **Then** the page names the account that was used, says that
   the batch may belong to another one, and keeps the batch open.

---

### User Story 3 - A refusal names its reason (Priority: P2)

One request was sent to a model without a price. Later the person sets a cost limit. The next Compose is refused and says that an earlier request has no known price, so the limit cannot be checked.

**Why this priority**: "it could go past your cost limit" sends the person to raise the limit, which does not help.

**Independent Test**: the studio window with a stand-in; one Compose without a price, then a price and a cost limit, one more Compose.

**Acceptance Scenarios**:

1. **Given** an earlier request of this window has an unknown cost, **When** a cost limit is set and Compose is started, **Then** nothing is sent and the message names that reason and what helps.
2. **Given** the same on the Create page, **Then** the same reason is named.
3. **Given** the request itself has no price, **When** a cost limit is set, **Then** the message says that this model has no price.

---

### User Story 4 - Changing a setting does not start the count again (Priority: P2)

As in MG-4354, story 2.

**Why this priority**: the same fault, already specified there.

**Independent Test**: MG-4354's `changedPriceKeepsTheCount` and the case below.

**Acceptance Scenarios**:

1. **Given** a request limit of 2 and one request sent on the Create page, **When** the person changes a limit, a price or another setting, **Then** exactly one more request can be sent.

### Edge Cases

- Several batches are open: each is stopped with its own account, and each gets its own sentence. One failure does not end the others.
- Stop is pressed twice, or after "stop accepted": it is sent again once per press. No batch is ever sent again.
- After an accepted stop the results name a request that was not sent: none is used, the batch stays open, as with Get results today.
- The studio is closed after "stop accepted": the next session shows the batch as open with the stop accepted.
- The record cannot be saved: the message says so; the batch stays open in this window.
- The provider no longer has the batch (after its keeping time): it stays open with today's way out (MG-3802, FR-012).
- An answer that arrived but whose saving fails: today's behaviour of Get results; nothing changes.
- The provider's address was changed: nothing is contacted, as today.
- A batch in a song that is open read-only: as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The program MUST tell apart: stop accepted, stop refused, stop not sent, and not known whether it arrived.
- **FR-002**: "Was stopped" and the record state `cancelled` MUST appear only when the provider accepted the stop and has ended the batch.
- **FR-003**: In every other case the batch MUST stay open, its worst case MUST keep counting, and both buttons MUST stay usable.
- **FR-004**: A stop that was refused, not sent or of unknown arrival MUST be shown as "not stopped" with its reason and the words that the batch may go on and be charged.
- **FR-005**: An accepted stop of a batch that has not ended MUST be shown as such and kept with the record, so that the next session shows it. Records without it MUST keep their bytes.
- **FR-006**: Every answer the provider returns for a stopped batch MUST be kept and shown as after Get results. None may be dropped because the stop was asked for.
- **FR-007**: A batch that ended without the stop MUST be closed as `finished`. What the provider says about a begun stop decides, not which button was pressed.
- **FR-008**: Stop and Get results MUST use the account that sent the batch. They MUST NOT change the chosen account and MUST NOT try another one.
- **FR-009**: If that account cannot be used, nothing MUST be contacted, and the message MUST name the account and what to do.
- **FR-010**: The account of a batch MUST be kept on this computer only, never in the song's folder, and never with its key.
- **FR-011**: If the account of a batch is not known, the message MUST name the account that was used.
- **FR-012**: Stop MUST send no batch and no request, and the program MUST NOT repeat a stop or ask for results by itself.
- **FR-013**: A refusal because an earlier request has an unknown cost MUST name this reason and what helps, on every page that can show it. A refusal because the model has no price MUST name that.
- **FR-014**: On the Create page the count MUST go on when a setting changes (MG-4354, FR-006).

### Requirement, test on the person's way, planted fault

The tests press the page's own buttons; a stand-in server on this computer answers. No real provider, no real key.

| Requirement | Test on the person's way | Planted fault that turns exactly this test red |
|---|---|---|
| FR-001 to FR-004 (1.1, AC-1) | `refusedStopIsNotStopped`: the server answers 400 to the cancel | today's message and closing |
| FR-004 (1.2) | `unreachableStopIsNotStopped`: connection closed; Offline chosen | the reply of the cancel not looked at when there is none |
| FR-001 (unknown) | `timedOutStopSaysNotKnown` | a time limit taken as a refusal |
| FR-005 (1.3) | `acceptedStopStaysOpen`, also after a restart | closed as soon as the stop is accepted |
| FR-006 (1.4) | `answersAfterTheStopAreKept` | the results of a stopped batch marked `cancelled` |
| FR-002 (1.5) | `stopCancelsQueued`, `stopKeepsAnswered` (today's tests, unchanged) | - (they guard what must stay) |
| FR-007 (1.6) | `endedBeforeTheStopIsFinished` | the state follows the button |
| FR-007 (stop of unknown arrival) | `lateStopIsFoundInTheResults`: the cancel times out, the later description names a begun stop | the state decided when the button was pressed |
| FR-008 (2.1, AC-2) | `stopUsesTheStartingAccount`, `resultsUseTheStartingAccount` | the account chosen now |
| FR-008 (2.2) | `startingAccountSurvivesARestart` | kept in memory only |
| FR-009 (2.3) | `goneAccountContactsNobody` | falling back to the chosen account |
| FR-010 | `songFolderHoldsNoAccount`: every file of the song's folder searched for the address and the key | the account written into the record |
| FR-011 (2.4) | `unknownAccountIsNamed` | the message without the account |
| FR-012 | `noBatchIsSentAgain`: the server's list after every case above | one more submission (as in MG-3847) |
| FR-013 (3.1, 3.2, AC-4) | `earlierUnknownPriceIsNamed` for Compose and for the Create page | the shared code for both reasons |
| FR-013 (3.3) | `missingPriceIsNamed` | the reason of 3.1 for both |
| FR-014 (4.1, AC-3) | `changedLimitKeepsTheCountOnCreate` | today's comparison of the kept connection |

### Key Entities

- **Batch record**: the file in the song's folder. New, only after an accepted stop that has not ended: the mark "stop accepted" with its time.
- **Account of a batch**: on this computer only: the batch's key and the name under which the account is chosen.
- **Outcome of a stop**: accepted, refused, not sent, not known; with the reason.

## Success Criteria *(mandatory)*

- **SC-001**: In 100 % of the cases of story 1 the page's sentence, the record and the server's own state of the batch agree.
- **SC-002**: 0 answers that the server returns for a stopped batch are lost.
- **SC-003**: 0 requests carry the key of an account other than the one that sent the batch.
- **SC-004**: 0 batches or requests are sent by Stop.
- **SC-005**: Each refusal of story 3 names its true reason, and no refusal of another kind names it.

## Assumptions

- The provider's public description (platform.claude.com, "Cancel a Message Batch", read 2026-12-23): after a stop the batch is "canceling", requests already in progress may still complete, and only then is it "ended";
  the description of the batch names the time at which a stop was begun. A batch belongs to a workspace of the provider, so another account cannot reach it.
- The name of an account is what the person chose (an e-mail address or the entry of the credential store). A new key under the same name is the same account.
- The page's group stays as it is; no new button.

## Out of scope and neighbours

- **MG-3847** (passed): introduced Stop. Its FR-002 "and close the batch" and FR-003 hold from now on only for an ended batch. Its folder is not edited; the build adds `amendments/001.md` there.
- **MG-3802** (passed): batches after a restart. **MG-4281, MG-4286** (passed): never another account's key. Used, not changed; `batchResultsRefused` stays green.
- **MG-4354**: builds the count that goes on (FR-014). MG-4316 only adds the test for the Create page. If MG-4316 is built first, it builds that count as MG-4354's plan describes it.
- **MG-4363, MG-4399, MG-4400**: kept paid answers of other ways. Not touched.
- The song factory (`factory run`, *Stop*) has no cancel at a provider. Not touched.
- Public page that names this behaviour: `docs/guides/ai-composer.md` names the test batch only in one sentence about counting. It gets two sentences: what Stop can and cannot do, and which account it uses. No other guide names Stop.
