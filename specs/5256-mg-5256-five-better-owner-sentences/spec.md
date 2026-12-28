# Feature Specification: Five better sentences of the owner's texts

**Feature Branch**: `feat/mg-5256-better-sentences`

**Created**: 2026-12-27

**Status**: Draft

**Input**: MG-5256. The owner read the list of new words since 26 December and approved it on 2026-12-27 with "Yes, approve it", the better versions of entries 11, 14, 15, 17 and
31 included. These versions replace the words in the program. Texts only.

## Clarifications

### Session 2026-12-27

Autonomous run: each answer is the writer's careful default and can be changed.

- Q: Entry 11 quotes one reason, a full history. What is said when the brief can't be listed for another reason? → A: Today's words, with that reason. The approved sentence tells the
  person to delete entries, which would be wrong advice there.
- Q: Entry 14 is one part of a longer line today: "The AI brief did not arrive (code): … It is not resent." Does that frame stay? → A: No. The approved sentence stands alone; the frame
  would say the same thing twice. Where a reply had arrived, the sentence that says where it is still follows. Entry 15 covers the whole line, so there the frame goes by itself.
- Q: When Claude Code ran, the line begins with "Call 1 was started with Claude Code and counts as a call." and today leaves out the sentence about a possible charge. → A: As today: then only
  "Cancelled. It is never sent again. Press "Close the open send" when you have checked it." follows.
- Q: Entry 17 for one send reads "It had already been sent". What when it isn't known that the request had left? → A: The second sentence is left out, as today.
- Q: And when several are closed and only some are known to have left? → A: "They had already been sent" would be untrue, so today's sentence stays in its place: "A request had already
  been sent, so it may still be charged."
- Q: Entry 17 gives the form for several only up to "They had already been sent, ...". How does it go on? → A: "so they may still be charged. Nothing was sent again; you can start a new run."
- Q: The older cost line "usage not reported; worst case charged" uses the same word. Does it change? → A: Not here. Entry 31 names the two lines about another or an unnamed model; the older
  line wasn't put to the owner. It is named for the next list.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After Stop the person reads what happened and what to do (Priority: P1)

In the window that writes a song from a sentence, the person presses Stop. They read whether something was sent, whether it can cost money, and what to do next.

**Why this priority**: these lines are about money, and today they speak of the reader as "the person".

**Independent Test**: stop a brief and a Write, before and after the request left; then close the open send.

**Acceptance Scenarios**:

1. **Given** a brief or a Write whose request had left, **When** the person presses Stop, **Then** the window says entry 14.
2. **Given** the same before the request left, **When** the person presses Stop, **Then** the window says entry 15, for the brief and for Write alike.
3. **Given** one open send whose request had left, **When** the person presses "Close the open send", **Then** the window says entry 17 for one.
4. **Given** several, all of which had left, **When** the person presses it, **Then** the window says entry 17 for several, with their number.
5. **Given** an open send that isn't known to have left, **When** the person closes it, **Then** the sentence about a charge is missing.

### User Story 2 - A full history says how to go on (Priority: P2)

The person asks the AI for a plan, and the history of requests is full.

**Why this priority**: nothing is lost and nothing costs; the old words were only hard to read.

**Independent Test**: fill the history, ask for a plan.

**Acceptance Scenarios**:

1. **Given** a full history, **When** the person asks for a plan, **Then** the page says entry 11 with the number of entries, and nothing is sent.
2. **Given** a song that can't be written to, **When** the person asks for a plan, **Then** today's words with that reason stay.

### User Story 3 - The cost record says "counted" (Priority: P3)

The person reads the cost of an answer that came from a model without a price, or that named no model.

**Why this priority**: the studio charges nothing itself; one word is wrong.

**Independent Test**: book such an answer, alone and in a batch, and read its reason.

**Acceptance Scenarios**:

1. **Given** an answer from a model without a price, **When** it is booked, **Then** its line says entry 31.
2. **Given** an answer that names no model, **When** it is booked, **Then** the same.

### Edge Cases

- A setting (Offline, Local only) stopped the send, or the send ended without a known outcome: today's words stay.
- A reply had arrived before Stop: entry 14 first, then where the reply is.
- Stop before the repair request left, and after it: entries 16 and 13 of the list, unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each place MUST show the approved sentence word for word, as in [contracts/texts.md](contracts/texts.md).
- **FR-002**: Only the words may change: when a text appears, the codes in the song's record, what is booked, what is sent and what stays open MUST be as before.
- **FR-003**: A sentence MUST be shown only where it is true (Clarifications: another reason than a full history; sends of which only some had left).
- **FR-004**: The contracts of MG-4784, MG-4805, MG-4806 and MG-4969 MUST hold the new words where they quoted the old ones, and no guide may quote the old ones.
- **FR-005**: Each sentence MUST have a test that compares it whole and that was seen red with the old words. Tests MUST use scripted providers only and make no outbound connection.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 entries appear word for word; entry 17 in both forms.
- **SC-002**: 0 tests about sending, booking and open sends change what they expect, apart from the words.
- **SC-003**: With the old words, every test of a changed sentence fails.

## Assumptions

- The approval is the file `owner-yes-wording-1.txt` of 2026-12-27; the list is `new-wording-APPROVED-1227.md` (SHA-256 begins 5c5a540604a8). Both are kept outside the repository, in `C:/GIT/MidiGenesis-tmp/closeout/`.
- Other words of the same windows wait for their own approval (wording-gate-11.md) and belong to another branch.
