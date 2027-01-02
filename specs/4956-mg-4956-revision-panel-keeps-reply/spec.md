# Feature Specification: The answer to a paid revision request is kept

**Feature Branch**: `feat/mg-4956-revision-reply`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-4956: "If the panel goes during a send, the reply is lost and the request stays 'sent, outcome unknown'. The answer must be
stored in the song whether or not the panel lives. Closing the variant panel waits for the generator without stopping it."

> **No provider is connected to these two panels today.** A person can't send a paid request from them yet, so nobody has lost an answer this
> way. **Nobody may connect a provider to them before this repair is on main** (lead, 2026-12-25).

## Clarifications

### Session 2026-12-26

- Q: Is the running request stopped when its panel goes? → A: No. It is paid for; it runs to its end and its outcome is stored.
- Q: What does a newly opened panel say about a request that still runs? → A: What it says today while it sends: a request is being sent, wait
  for its outcome. It asks nothing and sends nothing. It says so when the person tries to send that request again; until then its list shows
  "sent, outcome unknown".
- Q: What if the outcome can't be stored when no panel is left? → A: The request keeps "sent, outcome unknown". A copy outside the song would
  hold the person's music in a place they didn't choose.
- Q: May the offline generator be cut off in the middle of a variant? → A: It isn't cut off, its result is dropped. It costs nothing and can
  be made again with the same seed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The paid answer is in the song (Priority: P1)

A person sends a request to change a candidate. While the provider works, they close the panel, the song or the window. The answer that
arrives is stored in the song they sent it from.

**Why this priority**: the answer is paid for. Without it the request reads "sent, outcome unknown", and the only way on is to pay again.

**Independent Test**: hold a stand-in provider, take the panel away, let the provider answer, open the song again and read the request.

**Acceptance Scenarios**:

1. **Given** a request that is being sent, **When** its panel goes and the answer arrives afterwards, **Then** the song holds the answer as one
   new candidate, and the request reads "stored".
2. **Given** the same, **When** the whole song is closed before the answer arrives, **Then** the song holds the answer when it is opened again.
3. **Given** the same, **When** the provider fails or its answer is refused, **Then** the request reads "failed" or "refused" with its reason,
   not "outcome unknown".
4. **Given** a panel that is still open, **When** the answer arrives, **Then** it is stored once and the panel shows the outcome as before.
5. **Given** a panel that is still open, **When** the song's file can't be opened a second time, **Then** the panel stores the answer itself.

---

### User Story 2 - A request that still runs isn't sent twice (Priority: P1)

**Why this priority**: in the reopened panel the running request looks like one with an unknown outcome, and "Send it again?" would pay twice.

**Independent Test**: hold the stand-in provider, open a second panel for the same song and ask to send the request again.

**Acceptance Scenarios**:

1. **Given** a request whose answer is still awaited in this program, **When** the person asks in a newly opened panel to send it again,
   **Then** nothing is sent, no question is asked, and the panel says that a request is being sent.
2. **Given** the same request after its answer was stored, **When** the panel is opened, **Then** the request reads "stored".

---

### User Story 3 - Closing the variant panel doesn't hang (Priority: P3)

**Why this priority**: the offline generator costs nothing, but the window stands still until it has finished.

**Independent Test**: hold a stand-in for the offline generator, take the panel away and measure the time.

**Acceptance Scenarios**:

1. **Given** the offline generator is making a variant, **When** the panel goes, **Then** the panel is gone within 1 second, and no further
   variant starts.
2. **Given** the song is opened again, **When** the person looks at the job, **Then** the variant that was being made reads "interrupted", and
   Continue makes it.

### Edge Cases

- The program is closed during the send: it ends after the answer has been stored or the provider's own time limit has passed.
- The song is read-only or its file is gone when the answer arrives and no panel is left: the request keeps "outcome unknown", which is true.
- The panel is open and can't store the answer either: it says that the reply could not be stored and why; the request keeps "outcome unknown",
  and the answer is lost.
- The song was closed and opened again before the answer arrives: the answer is stored once; the open panel shows it when it is refreshed.
- A generator of a provider is running when the variant panel goes: closing still waits for it, so that a paid variant isn't dropped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The outcome of a sent revision request MUST be stored in the song from which it was sent, whether or not its panel, its window or
  the open song still exists.
- **FR-002**: Each sent request MUST get exactly one outcome.
- **FR-003**: A failure or a refused answer MUST be stored as such.
- **FR-004**: When the outcome can't be stored without the panel and the panel is open, the panel MUST store it.
- **FR-005**: While a request's answer is awaited in this program, the same request MUST NOT be sent again from any panel.
- **FR-006**: Closing the variant panel MUST NOT wait for the offline generator, and MUST NOT start another variant.
- **FR-007**: A variant that was dropped by closing MUST read "interrupted" and MUST be possible to continue.
- **FR-008**: Closing the variant panel MUST wait for the generator of a provider.
- **FR-009**: This feature MUST NOT connect a provider to either panel.

### Key Entities

- **Revision request**: the wish to change a stored candidate, with the state saved, sent, stored, refused or failed.
- **Outcome**: the one record that ends a sent request: stored, refused or failed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100 % of the answers that arrive after the panel or the song was closed are in the song, for a song whose file can be written.
- **SC-002**: 0 second sends of a request whose answer is still awaited in the same program.
- **SC-003**: The variant panel is gone within 1 second while the offline generator works.
- **SC-004**: Each acceptance point has a planted fault that turns its named test red.

## Assumptions

- No provider is connected here today; the tests use stand-ins. Whoever connects one later does so after this repair is on main, and sets the
  request's kind and number for the list of paid calls (MG-4789).
- Two programs with the same song open: each knows only its own running requests. The other program shows "sent, outcome unknown" and asks
  before it sends again, as today.
- Pressing Send with the same words in a newly opened panel makes a new request, which is paid for as well. FR-005 is about sending the same
  request again.
- When neither the song's file nor a panel is there, the answer is lost. Keeping it outside the song is not part of this feature.
- No new wording: the panel says "A request is being sent; wait for its outcome.", which exists.
