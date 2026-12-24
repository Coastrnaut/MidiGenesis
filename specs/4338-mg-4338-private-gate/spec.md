# Feature Specification: No AI request with a marked song (MG-4338)

**Feature Branch**: `spec/mg-4303-private-marks` (shared with MG-4303)

**Created**: 2026-12-23

**Status**: Approved (owner's yes of 2026-12-23 to MG-4303, stage 1)

**Input**: Part B of MG-4303: "every request says which song content it holds; one check reads the song's present marks directly before the send; every AI route refuses a song with any mark, before budget, consent and network."

The shared rules, words, codes and the list of routes R1 to R12 are in [MG-4303](../4303-mg-4303-private-marks/spec.md) and its contracts. They aren't repeated here.

## Clarifications

### Session 2026-12-23

- Q: Which song's marks count when the person opens another song before a prepared request is sent? → A: Those of the song the request was made from.
- Q: What is a request made in a test or by a future route that says nothing? → A: Refused. There is no exception for tests, because a route that is forgotten looks exactly like that.
- Q: May a request without any song content go out while a song with marks is open? → A: Yes for a connection check (R11) and a batch of new songs (R10): they send nothing of the open song. R3 to R5 (New song with AI, Compose with AI, *Generate > Compose*) are refused in stage 1 when asked from inside a marked song, because their brief is stored in it (MG-4303). New song with AI started for a new song beside the marked one sends only what is typed there and is not refused. A batch whose brief or example comes from a marked song is refused (MG-4303, R10).
- Q: Is a model on this computer an AI here? → A: Yes (owner question O2, recommended answer).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A marked song never reaches an AI (Priority: P1)

A person marked a track. Whatever AI feature they start with this song, nothing is sent, and they read why.

**Why this priority**: this is the promise itself.

**Independent Test**: start each AI feature with a stand-in model on a song with one mark and count what the stand-in receives.

**Acceptance Scenarios**:

1. **Given** a song with one marked track, **When** the person uses Ask, Section edit, Global change, Regenerate, Vary, Revise, the Composer's roles, or the critique, **Then** the stand-in receives 0 requests and the person reads that parts of the song are private.
2. **Given** a song without marks, **When** the same features are used, **Then** the request text is the same, byte for byte, as before this feature.
3. **Given** a marked song is open, **When** the person checks a connection or starts a batch of new songs, **Then** the request goes out as before and holds nothing of the marked song.
4. **Given** a marked song is open, **When** the person starts New song with AI, Compose with AI or *Generate > Compose* from inside it, **Then** the stand-in receives 0 requests and the person reads that parts of the song are private (stage 1).

### User Story 2 - A mark set in between counts (Priority: P1)

A person prepares a request, sets a mark, and then sends.

**Why this priority**: requests can wait for minutes in a list, in a preview or for a rate limit.

**Independent Test**: set the mark between the preparation and the send.

**Acceptance Scenarios**:

1. **Given** a prepared request, **When** a mark is set before the send, **Then** nothing is sent.
2. **Given** a role's conversation with several requests, **When** a mark is set after the first, **Then** the next request isn't sent and the results so far stay.
3. **Given** a request waits for a rate limit, **When** a mark is set, **Then** the retry isn't sent.
4. **Given** a request made from song A, **When** song B is open at the send and song A has a mark, **Then** nothing is sent.

### User Story 3 - A refusal costs nothing and starts nothing else (Priority: P2)

**Why this priority**: a refusal that books cost or moves to another provider would be a new fault.

**Independent Test**: compare the cost record, consent questions and calls of all providers before and after a refusal.

**Acceptance Scenarios**:

1. **Given** a marked song and no consent yet, **When** a feature is started, **Then** no consent question appears, no cost is recorded, and no other provider or model is tried.

### Edge Cases

- The song was closed or can't be found at the send: refused.
- The marks can't be read: refused, the whole song counts as private.
- A route that says nothing about its content: refused, and the person reads that the program can't tell what the request holds.
- A stored answer or draft arrives from before the mark: see MG-4303 FR-027 and MG-4340.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every request to a model MUST state whether it holds song content and, if so, of which song (MG-4303 FR-020). The statement is never sent and never changes the request's fingerprint.
- **FR-002**: One common check MUST run directly before each send, for every provider and every attempt, and read the present marks of that song (MG-4303 FR-021).
- **FR-003**: The check MUST refuse a missing statement, a song that can't be found, unreadable marks and, in stage 1, any mark.
- **FR-004**: Each route R1, R2 and R6 to R9, and R3 to R5 when asked from inside a marked song, MUST ask the same question before consent, cost record, preview and network.
- **FR-005**: A refusal MUST count as "nothing was sent": no cost, no call counted, no retry, no other provider or model (MG-4303 FR-023).
- **FR-006**: Saved, waiting and repeated requests MUST be checked again at each send (MG-4303 FR-022, FR-024).
- **FR-007**: Requests of songs without marks and requests without song content MUST stay the same, byte for byte (MG-4303 FR-018).
- **FR-008**: A refusal MUST name the reason in one plain sentence of MG-4303's contract and MUST NOT quote the marked content.

### Key Entities

- **Statement of content**: none given, no song content, or full song content with the way to read the present marks of that song.
- **Present marks**: the marks that count for the song now, on every branch.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 requests of a marked song on each of R1, R2 and R6 to R9, and on R3 to R5 when asked from inside a marked song, in tests of
  the person's way.
- **SC-002**: Every value in the program's list of places that can send is covered by a test that a missing statement is refused.
- **SC-003**: For a song without marks, 100% of the compared request texts are unchanged.
- **SC-004**: Each planted fault in the contract's table for R1 to R11 makes its test fail.

## Assumptions

- The marks themselves come from MG-4303; the MCP servers (R12) are MG-4339.
- No person uses this part alone: MG-4338 to MG-4342 are published together (MG-4303 FR-037).
- Claude Code continues an answer by itself inside one started request; a mark set meanwhile stops the next request.
