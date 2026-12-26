# Feature Specification: A factory pause names the songs already sent

**Feature Branch**: `feat/mg-4802-paid-answers-kept`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4810: "A factory pause or stop between two songs says 'nothing was sent' although songs of this run were sent. It must say 'no further song was sent; N were sent before'."

## Clarifications

### Session 2026-12-25

Autonomous run: these are the author's defaults, not answers of the owner; each can be changed later.

- Q: Does the number cover the whole batch or only this start? → A: Only this start, as the lead's text says "songs of this run"; the batch's own list names all songs.
- Q: Does a second attempt of the same song count? → A: Yes, each request that left counts, because each one used something.
- Q: Which messages change? → A: Only those about a halt between two songs. A refusal before the first song and a message about one song keep their words.
- Q: What number is named when songs are still going at the halt? → A: The number is put in when the last of them has ended, because one of them may turn out not to have left (judge, 2026-12-26).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A halted batch says what it already sent (Priority: P1)

Someone starts a batch of songs and leaves. After some songs the usage limit is reached and the batch pauses. Today the message ends with "nothing was sent". They read it as "this start used nothing", and may plan their usage or repeat songs on a false basis.

**Why this priority**: the sentence is false, and it is about usage that was spent.

**Independent Test**: let a batch of three songs reach a limit after the first one and read the message and the stored state.

**Acceptance Scenarios**:

1. **Given** a start that sent one song, **When** the usage limit halts it before the second, **Then** the message says "no further song was sent; 1 was sent before" and nowhere "nothing was sent".
2. **Given** a start that sent one song, **When** the next one is not started because there is no room for it under the limit, **Then** the message says the same.
3. **Given** a start that waits for the reset after one song, **When** the longest wait runs out, **Then** the message says the same.
4. **Given** any of these, **When** the stored state of the batch is read later, **Then** it holds the same words.

---

### User Story 2 - Several batches in turn count together (Priority: P2)

Someone sends the songs of two batches in turn with one command. The first position sends a song of batch A; at the second position batch B halts. Batch B itself sent nothing, but the command did.

**Why this priority**: the same false sentence by a less frequent way.

**Independent Test**: two batches with one song each; the limit is reached after the first.

**Acceptance Scenarios**:

1. **Given** one song of batch A was sent, **When** batch B halts at its first song, **Then** the message says "no further song was sent; 1 was sent before".

---

### User Story 3 - A start that sent nothing keeps its words (Priority: P2)

**Why this priority**: "nothing was sent" is right and useful there.

**Independent Test**: start a batch when the limit is already reached.

**Acceptance Scenarios**:

1. **Given** a start that sent no song, **When** it halts, **Then** the message says "nothing was sent" as before.
2. **Given** an earlier start sent a song and this one halts before its first, **When** the message is read, **Then** it says "nothing was sent".

### Edge Cases

- A song was started and then refused before its request left, while others go on: it isn't counted.
- The cost cap says "nothing more was sent" without a number, as before; it is true.
- A song is still under way when the batch halts: it was sent, so it counts.
- A song was refused before its request left: it doesn't count.
- A halt text that says nothing about sending stays as it is.
- The message about a single song that was not sent stays as it is; it is about that song.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a start halts between two songs after it sent at least one, its message MUST say "no further song was sent; N were sent before" ("1 was sent before" for one) in the place of "nothing was sent".
- **FR-002**: N MUST be the number of songs whose request left since this start, including songs still under way and repeated attempts, and excluding songs refused before their request left. With several songs at once N MUST be counted after the last of them has ended.
- **FR-003**: When one command sends the songs of several batches in turn, N MUST count across them.
- **FR-004**: A start that sent no song MUST keep the words of before, also when earlier starts sent songs.
- **FR-005**: The shown message and the stored state MUST hold the same words.
- **FR-006**: What is sent, when a batch halts, reason codes and exit codes MUST stay as they are.

### Key Entities

- **Start**: one run of the command, from its start to its end. It can cover several batches.
- **Halt**: a pause or a stop between two songs, with a reason code and a message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested halts the number in the message equals the number of songs sent since the start.
- **SC-002**: In 0 of the tested halts between two songs after a sent song does the message say "nothing was sent". A halt because of one song ("cell 2: ... nothing was sent") is about that song and is not counted here.
- **SC-003**: With each planted fault the test turns red.

## Assumptions

- The sentence is a default for the owner. It was given by the lead.
- The way a batch counts usage and reserves room (MG-4573, MG-4588) is out of scope.
- The studio's own batch view shows the same message and needs no text of its own.
