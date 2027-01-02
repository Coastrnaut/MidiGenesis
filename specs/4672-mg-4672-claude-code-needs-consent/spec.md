# Feature Specification: Claude Code can't go online before its consent

**Feature Branch**: `feat/small-s2-cost-consent`

**Created**: 2027-01-01

**Status**: Draft (the test rows were written before this revision of the spec)

**Input**: MG-4672: "Claude Code can't go online before its consent." Claude Code goes online while no network mode is chosen, although MG-139 promises zero network until something is switched on. To check first: does the consent for Claude Code count as switching on? Acceptance: (1) a Claude Code call can't start without the person's consent; (2) the address rule of MG-139 has test rows for 172.16/12 and for multicast. The check found that the program does both already; only the rows were missing.

## Clarifications

### Session 2027-01-01

5 questions. Answered from the ledger's notes, the owner's rules and the code; no person was asked.

- Q: May Claude Code go online while no network mode is chosen? → A: Yes, after its own consent. MG-4110 AC-3 and the owner's rule of 2026-12-13 decided it. An unchosen mode doesn't stop it; the missing consent does.
- Q: What counts as a call? → A: A start of Claude Code that carries the song's text or a prompt, and the reading of the usage, which goes online too. Asking the program for its version or its options is none.
- Q: What is the consent of a batch? → A: The approval of its exact plan, once (owner decision 201).
- Q: Must the usage reading have a consent check of its own, below the window and the batch? → A: Not for this feature, which changes no program code. The window and the start of a batch ask for the consent first. One place does not ask again: a batch that waits for the usage to reset. That is a gap against FR-001, see the tasks.
- Q: Is anything in the program changed? → A: No.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No call without consent (Priority: P1)

A person has chosen Claude Code but has not allowed it for this song. Whatever they press, nothing of the song leaves the computer until they say yes.

**Why this priority**: privacy, and the person's subscription is used.

**Independent Test**: try to send a song without a consent, with a stand-in for Claude Code that counts its starts.

**Acceptance Scenarios**:

1. **Given** no consent for this song, **When** something wants to send through Claude Code, **Then** it is refused with the reason "consent required" and no call is started.
2. **Given** a consent that was taken back, or one for another model, another version of Claude Code or another consent text, **When** something wants to send, **Then** it is refused in the same way.
3. **Given** a batch of songs whose plan wasn't approved, **When** it is started, **Then** no song is sent.
4. **Given** no consent for this song, **When** the send window opens, **Then** the person's usage isn't read, because that reading goes online too.
5. **Given** a consent for this song and no chosen network mode, **When** the person sends, **Then** the call may start: the consent is the switching on.

---

### User Story 2 - Private and multicast addresses are no online services (Priority: P2)

A person enters an address as an online service that belongs to their own network or to a group of devices. It is refused.

**Why this priority**: a request to such an address would reach another device in the person's network.

**Independent Test**: the address table of the network rules, without a network.

**Acceptance Scenarios**:

1. **Given** the first and last address of 172.16/12, an address near the start and the last address of the multicast range, and an IPv6 multicast address, **When** one is named as an online service, **Then** it is refused as a private or special address.
2. **Given** the public addresses just outside those ranges, **When** one is named, **Then** it is refused only because nobody allowed it.

### Edge Cases

- The person chose Offline or Local only: Claude Code is refused before the consent is even asked (MG-4104, MG-4279). Unchanged.
- The consent is taken back between pressing Send and the start: the last look before the start refuses.
- The program is asked for its version and its options before the consent. These questions hold no prompt and nothing of the song. They are not calls, see the clarifications.
- The usage reading itself has no consent check of its own; the window and the start of a batch ask for the consent before they read.
- A batch waits for the usage to reset, and the person takes the approval back meanwhile: no further usage reading may start. Today the readings go on until the limit is free; no song is sent. Open, see the tasks.
- The other private ranges have had their rows since MG-139 and MG-4072.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Claude Code call MUST be refused before its start without a consent of the person that stands and fits the song, the model, the version and the text (built before this feature).
- **FR-002**: A batch through Claude Code MUST NOT send a song before its plan was approved (built before this feature).
- **FR-003**: The send window MUST NOT read the usage before the consent (built before this feature, MG-4439).
- **FR-004**: 172.16.0.0, 172.31.255.255, 224.0.0.1, 239.255.255.255 and ff02::1 MUST be refused as private or special addresses, and 172.15.255.255, 172.32.0.0 and 223.255.255.255 as not allowed by the person. Each MUST have its own test row.
- **FR-005**: No program code and no text for the person changes.

### Key Entities

- **Consent for Claude Code**: belongs to one song, one model, one version and one text; can be taken back.
- **Approved plan**: the person's one yes for a batch.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Without a consent that stands, 0 calls are started in every tested way of sending.
- **SC-002**: All 8 rows are in the test and pass.
- **SC-003**: Taking away the rule for 172.16/12 or the rule for multicast turns at least one of the new rows red.

## Assumptions

- MG-4110 and the owner's rule of 2026-12-13 (opt-in, announced, consent before the first call) decide the question of the input.
- Test-only change.
