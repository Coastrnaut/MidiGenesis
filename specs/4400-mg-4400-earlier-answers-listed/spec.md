# Feature Specification: A later answer that can't be stored doesn't hide the earlier ones (MG-4400)

**Feature Branch**: `fix/studio-kept-answers`
**Created**: 2026-12-23
**Status**: Draft
**Input**: MG-4400 (cost; found by reader DD by reading): "if a later answer can't be stored, the earlier ones stay in the song but
don't show in Approvals until it is reopened; the window says only 'Not created'. AC: earlier answers are listed at once; the message
says what was kept. Follows MG-4048."

## Checked in the code (2026-12-23)

- An AI action (Regenerate, Vary, Revise) can ask for several alternatives. MG-4048 stores each answer before the next request.
- When storing one of them fails, the action stops at once and reports only that failure. The step that hands the stored answers to
  Approvals is never reached, and neither is the action's own result.
- Approvals lists only answers of actions that ended. So the paid answers are in the song but nowhere on the screen.

## Clarifications

### Session 2026-12-23

No one was there to ask; each answer is a recorded default that can be changed.

- Q: Could the first answer be listed as soon as it is stored, while the next request is still on its way? → A: No. The action counts as
  under way until it ends, so that a stop of the program in between is still shown as "outcome unknown". The answers are listed when the
  action ends.
- Q: Is the answer that couldn't be stored kept for another try? → A: No (see Assumptions). The message says that it arrived.
- Q: What lists the answers when even the hand-over can't be written? → A: "Open approvals" in the same window, and reopening the song as
  today. No timer writes to a locked song.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The answers that were stored are listed at once (Priority: P1)

A person asks for three alternatives of a bass line. The first two arrive and are stored. The third arrives, but the song can't store
it. The first two are listed in Approvals right away, and the window says: two of three are stored and wait in Approvals, the rest
stopped, and why.

**Why this priority**: both answers were paid for. Today the person thinks that nothing came and pays again.

**Independent Test**: Vary with AI in the studio window with a scripted stand-in model, three alternatives, and a song that refuses the
third one.

**Acceptance Scenarios**:

1. **Given** three alternatives asked for and a song that can't store the third, **When** the action ends, **Then** Approvals lists two,
   the song is unchanged, no further request was sent, and the window says how many of how many are stored, where they wait, and why the
   rest stopped.
2. **Given** the same, **When** the person opens Approvals from that window and approves one, **Then** it is applied as any other.
3. **Given** the same, **When** the person looks at the action's record, **Then** it counts all three requests, names the two stored
   answers and the failure.

---

### User Story 2 - The song can't be written at all any more (Priority: P2)

After two stored answers another program holds the song file for longer. Not even the hand-over to Approvals can be written. The window
says that two answers are safe in the song and not listed yet. "Open approvals" lists them as soon as the song can be written.

**Why this priority**: rarer, but the loss looks the same to the person.

**Independent Test**: the same with a second program that keeps the song file locked from the third answer on.

**Acceptance Scenarios**:

1. **Given** two stored answers and a song file that stays locked, **When** the action ends, **Then** the window says that 2 of 3 answers
   are stored in the song, that they aren't listed yet and why, that the third arrived but couldn't be stored, and that nothing is sent again. It doesn't say "Not created".
2. **Given** that message and a song file that is free again, **When** the person presses "Open approvals", **Then** both are listed.
3. **Given** that message and a song file that is still locked, **When** the person presses "Open approvals", **Then** the window says
   so again and nothing is lost.

### Edge Cases

- The answers are listed, but the end of the action can't be recorded: the window says exactly that, not that they aren't listed. "Open
  approvals" records the end and opens.
- The first answer already can't be stored: nothing was kept. The window says "Not created" with the reason, as today.
- An earlier answer was refused by the checks and kept as a refused answer, none was stored, and then storing fails: the action ends as
  failed and the window says where the refused answer is kept.
- The same, and the answer that couldn't be stored stays in the window (amendment 001): FR-007 holds here too. The window says why the last
  answer isn't stored and also where the refused one is kept, and says the second again after "Discard the answer". When the end of the action
  can't be written then, it gives the reason. Since MG-4448 the window doesn't say where the refused answer is kept, and
  after the discard it doesn't give the reason (found by the outside reading of 2026-12-28). T017 repairs both.
- The answer that couldn't be stored is itself lost: the window says that it arrived and couldn't be stored. It isn't asked for again by
  itself.
- An alternative that equals an earlier one counts once, as today.
- The program stops before the hand-over: the answers are listed as recovered on reopening (today's behaviour).
- The person asks again in the same window while answers are not listed yet: they are listed first. When that fails, nothing is sent.
- The action's window is closed while answers are not listed yet: they stay stored in the song and are listed as recovered on reopening.
- The studio keeps the approvals on its Review page: "Open approvals" opens them there. Before, it opened the composer panel, which has no
  approvals in this window (found by the first run of the tests, 2026-12-23).
- Offline alternatives: made by the studio's own engines; unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When storing a later answer fails, every answer stored before in the same action MUST be listed in Approvals when the
  action ends, without opening the song again.
- **FR-002**: When storing an answer failed, the window MUST say how many answers are stored out of how many asked for, where they wait, and why the rest stopped. It
  MUST say that the answer which couldn't be stored had arrived. This holds in the cases of FR-004 too.
- **FR-003**: The action's record MUST count every request sent, name the stored answers and name the failure. It is written with the
  hand-over; until then the action shows as "outcome unknown".
- **FR-004**: When the hand-over itself can't be written, the window MUST say that the answers are stored but not listed yet; when only
  the end of the action can't be written, that they are listed but the end isn't recorded yet. "Open approvals" MUST try what is missing
  again before it opens. When only the end still can't be recorded, it opens all the same and the window says so.
- **FR-005**: Nothing MUST be sent after a storing failure, by the action or by the later hand-over.
- **FR-006**: When nothing was stored or kept, the action MUST fail with the reason, as today.
- **FR-007**: When only refused answers were kept, the action MUST end as failed and the window MUST say where they are kept. When that
  end can't be written either, the window MUST give the reason, as for an action that failed.
- **FR-008**: The song MUST NOT change by any of this.
- **FR-009**: The user guide MUST say what happens to earlier answers when a later one can't be stored.

### Key Entities

- **Stored answer**: an alternative of the action that is in the song as a candidate and waits for a decision.
- **Hand-over**: the step that ends the action and lists its stored answers in Approvals.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With 3 asked for and the third not storable, 2 of 2 stored answers are listed at once and 0 further requests are sent.
- **SC-002**: The window's message names both numbers and the reason in 100% of these cases, and never "Not created" when an answer was
  stored.
- **SC-003**: After the song file is free again, 1 press on "Open approvals" lists 2 of 2.
- **SC-004**: Each planted fault listed in quickstart.md makes the acceptance test named beside it fail.
- **SC-005**: docs/guides/ai-composer.md says that the stored answers wait in Approvals.

## Assumptions

- The answer that couldn't be stored isn't kept in memory for a later try. That would be a new capability; it is named as open.
- The message comes from the window of the action. A command-line run of the same action has no such window; it gets the same record.
- FR-001 and FR-002 replace the exception for a failed storing in MG-4048 FR-004 (amendment 001 there).
- Builds on MG-4048 (each answer stored before the next request), MG-4131 (refused answers kept) and MG-1456 (recovered answers on
  reopening).
