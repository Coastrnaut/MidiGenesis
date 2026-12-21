# Feature Specification: Resume a submitted batch after a restart

**Feature Branch**: `feat/g-privacy-2`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3802, split from MG-1330 (decision 322). A batch may take up to 24 hours, so the program is often closed before
the results are there. MG-3801 keeps an open batch only while the program runs. This feature keeps the batch records in the
song workspace and picks them up when the song is opened again. It never sends anything by itself. It is built and tested
only against a stand-in server on this computer.

## Clarifications

### Session 2026-12-21

Answered with documented defaults (no blocking questions, project rule); each default is the cautious choice.

- Q: Are the results of an open batch read automatically when the song is opened? → A: No. Opening contacts nothing; the
  person asks for the results. This keeps the rule that reopening never contacts a provider.
- Q: Does an uncertain batch count again in every later session? → A: No. It counts in the session that marked it uncertain.
  Session totals start at zero after a restart, as for every other uncertain request, but it stays shown.
- Q: Can the person remove an uncertain or damaged record in the window? → A: No, not in this feature. The text names the
  file of a damaged record or of a batch whose results cannot be read, so the person can move it away.
- Q: What may be done with an answer to a request whose text is no longer known? → A: It is shown when it passes the checks
  that need no request text (size, hidden characters, instruction-override text, well-formed structure where the record says
  that structure was asked for). An answer with a tool call is not used.
- Q: Are records kept with the song's versions, archives and backup copies? → A: No, only in the song's folder on this
  computer.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A submitted batch survives a restart (Priority: P1)

A person sends a batch, closes the program and opens the song again later. The batch is still listed as open, its highest
cost still counts, and the person gets its results without sending or paying again.

**Why this priority**: a forgotten batch is money spent for nothing, and sending it again would cost the same twice.

**Independent Test**: send a batch to a stand-in, close the window, open the same song in a new window, and count what the
stand-in receives while the results are read.

**Acceptance Scenarios**:

1. **Given** a song with a submitted batch, **When** the song is opened again, **Then** the window says that a batch is with
   the provider, the control to get results is enabled, and nothing is contacted.
2. **Given** that reopened song, **When** the limits are checked for a new batch or a normal request, **Then** the open
   batch counts at the highest amounts that were fixed when it was sent, also when the prices have changed since.
3. **Given** that reopened song, the same provider address, consent and key, **When** the person asks for the results,
   **Then** they are read and matched by name, booked once, and the stand-in has received one submission in total.
4. **Given** results that were collected, **When** the song is opened a third time, **Then** no batch is open.
5. **Given** a reopened song and a different provider address, **When** the person asks for the results, **Then** neither
   address is contacted and the batch stays open.
6. **Given** a song that is open when another song is opened, **When** the person asks for the results, **Then** the open
   batch of the first song still counts and its record is updated in the first song's folder, not in the other's.

---

### User Story 2 - A record that was never confirmed is uncertain (Priority: P1)

The program stopped after it saved the record and before it knew the answer. The provider may or may not have the batch. The
person sees that, and the program does not send it again.

**Why this priority**: sending again could pay twice; hiding it would hide money that may have been spent.

**Independent Test**: put a saved record into a song's folder, open the song, and check the text, the amounts and that
nothing is contacted.

**Acceptance Scenarios**:

1. **Given** a record in the state "saved", **When** the song is opened, **Then** the window says that it is not known
   whether the provider took the batch and that it will not be sent again; nothing is contacted.
2. **Given** that song, **When** the limits are checked, **Then** the batch counts at its highest amounts in this session.
3. **Given** that song, **When** it is opened again after that, **Then** the record says "uncertain" and is still shown.
4. **Given** an uncertain batch, **When** the person asks for results, **Then** nothing is contacted for it, because there
   is no provider's name to ask for.

---

### User Story 3 - A damaged record is not ignored (Priority: P2)

A record file that cannot be read is named to the person. The other records still work.

**Why this priority**: a silent loss would hide an open paid batch; a refusal of the whole song would lose the music.

**Independent Test**: put a damaged file beside a good record and open the song.

**Acceptance Scenarios**:

1. **Given** one damaged and one good record, **When** the song is opened, **Then** the good batch is open, the text says
   that one record cannot be read and names its file, and the damaged file is unchanged.
2. **Given** a damaged record, **When** a new batch is offered, **Then** there is no offer, because its cost is unknown.

### Edge Cases

- The song is open read-only: its batches are shown and count, but no batch can be sent from it, because no record can be
  kept. Its files are not changed.
- The record says "submitted" but the provider no longer has the batch: the results cannot be read, the batch stays open, and
  the person sees the provider's message and the name of the record's file (FR-012). Nothing is sent.
- The same song is opened twice in one session: each batch is counted once.
- The record of a batch cannot be updated after its results were read: the person is told; the next opening asks again,
  which reads and never sends.
- A request offered tools: after a restart the request text is not known, so an answer that calls a tool cannot be checked
  and is not used. Its use is still booked.
- Records with the earlier form (without amounts) were never written to a song, so there is nothing to convert.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a batch is sent, its record MUST be kept in the folder of the open song, and it MUST be updated after
  the answer and after the results. Without a writable song folder nothing is sent.
- **FR-002**: A record MUST hold: its own name, the time it was made, the state, the provider's name of the batch, the
  provider address, the model, and for each request its name, its fingerprint, its highest amounts and whether a structured
  answer was asked for. It MUST NOT hold request text, answer text, a key or a file path.
- **FR-003**: Opening a song MUST read its records without contacting anything and without sending anything.
- **FR-004**: A record in the state "submitted" MUST become an open batch again, with the amounts of the record. It counts
  against every limit for batches and for normal requests until its results are booked.
- **FR-005**: The results of a resumed batch MUST be collected under the rules of MG-3801 (same address, size limits,
  matching by name, redaction, no resend), checked for size, hidden characters, instruction-override text and, where the
  record says so, well-formed structure; an answer with a tool call MUST NOT be used. Each result MUST be
  booked once, at the highest amounts of the record where the provider reports no use.
- **FR-006**: A record in the state "saved" MUST be shown as uncertain, counted in this session at its highest amounts,
  marked "uncertain" in the song folder when that is writable, and never sent.
- **FR-007**: A record in the state "uncertain" MUST be shown each time the song is opened. It is not counted again, because
  it was counted in the session that marked it.
- **FR-008**: A record that cannot be read or does not hold what FR-002 names MUST be left unchanged and named in the
  window. While there is one, no new batch is offered.
- **FR-009**: Records MUST be written so that a crash leaves the old or the new record, never a part of one. A new record
  MUST NOT replace another record.
- **FR-010**: A record MUST be updated in the song folder it came from, also after another song was opened. Opening the same
  song again in one session MUST NOT count a batch twice.
- **FR-011**: Batch records MUST NOT be part of a portable archive or a backup copy, so that a copied song does not count or
  collect the batch a second time and restoring an older copy does not forget it.
- **FR-012**: When the results of a resumed or open batch cannot be read, the window MUST name the file of its record. The
  person can move that file away and open the song again; the batch then no longer counts.

### Key Entities


- **Batch record**: what is kept about one batch (FR-002).
- **Batch folder**: the place in the song's folder that holds the records.
- **Resumed batch**: an open batch that was read from a record instead of being sent in this session.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Over one send, three openings and one collection, the stand-in receives exactly one submission.
- **SC-002**: Opening a song with records leads to 0 connections in every tested state.
- **SC-003**: The amounts an open batch counts for are the same before and after the restart, to the last digit.
- **SC-004**: No record contains a word of the planted request text, answer text or key.
- **SC-005**: Three planted faults (a restart that drops the batch; a resumed batch that is submitted again; a saved record
  that is sent at opening) each make the test of that point fail.

## Assumptions

- Only the status-check request can be sent as a batch from the window today, so the results are shown in the window and
  belong to no version of the song.
- The normal session totals start at zero after a restart, as before. Only batches carry over.
- The program does not remove finished records; they are small and show what was sent.
- Depends on MG-1330 and MG-3801. Real provider behaviour is not tested here: a real batch needs the owner's approval of
  spend.
