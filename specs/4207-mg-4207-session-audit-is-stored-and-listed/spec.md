# Feature Specification: The kept record of an AI session is stored with the song and can be opened under Tools > Transcripts (MG-4207)

**Feature Branch**: `feat/mg-4207-session-audit-stored` (based on `fix/mg-4171-session-audit`, which redacts tool calls)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Split from MG-4171 (its AC-2). Ledger acceptance: AC-1 with transcripts switched on, a session run with the
fake provider is stored with the song and listed under Tools > Transcripts (planted fault: the layer that writes it is
missing today); AC-2 with transcripts off, nothing is stored and the list says why it is empty; AC-3 stored text is
redacted and encrypted as MG-491 requires, expires with the retention of MG-4173 and stays out of the portable archive by
default; AC-4 deleting a record changes no music; AC-5 the hash of the accepted score is stored with its session.

**Lead ruling (2026-12-22)**: the store is the song workspace's provider audit (MG-490), the one durable store; the
MG-180 audit files get no new writer. Text stays off until the person switches transcripts on.

## Clarifications

### Session 2026-12-22

Autonomous run: documented, reversible defaults (lead decision under the standing rule), not owner approvals.

- Q: Which session does a recorded exchange belong to? → A: The studio session: the label the studio already uses for
  the song's spend record (one per studio start), with the role "composer_session" or "ai_song_flow".
- Q: Where is a failure to record or keep named to the person? → A: On the studio status line, naming what was not
  kept and the reason code, once per exchange; the exchange's answer is shown unchanged.
- Q: In what form is the answer kept? → A: The redacted answer text, then one line per tool call,
  `tool_call <name> <id>: <redacted input>`, the same line form as MG-4171's request text.
- Q: What does the hourly check do when no song is open? → A: Nothing; it acts on the open song only.

## What is missing today (by reading main at 837576e347)

- The studio builds its AI chains (composer session, AI song flow) without the song's provider audit, so no exchange is
  recorded with the song (src/qt/provider_factory.cpp:422 adds it only when asked; src/gui/mainwindow.cpp:262 never asks).
- Nothing ever writes a transcript into the song's encrypted transcript store (MG-491).
- Tools > Transcripts opens only when a transcript connection was handed to the window, which nothing does
  (src/gui/mainwindow.h:350), so the person sees "no workspace project is open" even with a song open.
- No accepted score is ever tied to the exchange that produced it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An AI session is kept with the song and listed (Priority: P1)

With a song open and transcripts switched on under Tools > Transcripts, the person runs an AI session. Each exchange is
recorded with the song, and its redacted, encrypted text is kept. Tools > Transcripts lists one row per kept exchange.

**Why this priority**: The planted fault; without it the switch and the list do nothing.

**Independent Test**: In the studio over a song folder, switch transcripts on in Tools > Transcripts, run one AI
request through the studio's own chain with the fake provider, reopen Tools > Transcripts: one row is listed, and the
song holds one recorded exchange tied to it.

**Acceptance Scenarios**:

1. **Given** a song is open and transcripts are on, **When** an AI exchange completes, **Then** the song holds one
   recorded exchange and one kept transcript for it, and Tools > Transcripts lists it with its creation and expiry time.
2. **Given** a song is open, **When** the person opens Tools > Transcripts, **Then** the dialog opens for that song
   (not the message that no workspace project is open).
3. **Given** the song was opened read-only (another instance edits it), **When** the person opens Tools > Transcripts,
   **Then** it shows the list read-only with the reason, and no exchange of this instance is kept.

---

### User Story 2 - With transcripts off nothing is kept, and the list says why (Priority: P1)

Transcripts are off by default. With them off, no text of any exchange is kept, and Tools > Transcripts says the list is
empty because transcripts are off and how to switch them on.

**Why this priority**: The privacy default; ledger AC-2.

**Independent Test**: With transcripts off, run one AI exchange: no transcript is kept, the list is empty and its text
names the reason.

**Acceptance Scenarios**:

1. **Given** transcripts are off, **When** an AI exchange completes, **Then** no transcript text is kept.
2. **Given** transcripts are off and none is kept, **When** the person opens Tools > Transcripts, **Then** the list
   says it is empty because transcripts are off, and that switching them on keeps new exchanges only.
3. **Given** transcripts are on but none has been kept yet, **When** the person opens the list, **Then** it says that no
   exchange has been kept since they were switched on, or that kept ones expired or were deleted.
4. **Given** this computer cannot encrypt transcripts, **When** transcripts are on and an exchange completes, **Then**
   nothing is kept and the list says that this computer cannot encrypt transcripts, so none are kept.

---

### User Story 3 - Kept text is private, expires and stays out of exports (Priority: P1)

The kept text is the redacted request and answer (tool calls included, as MG-4171 redacts them), encrypted before it is
written. Expired transcripts are removed when the song is opened and while the studio runs, and the person is told how
many were removed. A portable archive of the song never includes transcripts unless an existing export option says so.

**Why this priority**: Ledger AC-3; privacy and retention.

**Independent Test**: A kept transcript holds no planted name or path; one past its expiry is removed when the song is
opened again and the status says one transcript was removed; the song's export leaves transcripts out.

**Acceptance Scenarios**:

1. **Given** an exchange whose request and tool calls hold a file path, an e-mail address and this computer's account
   name, **When** it is kept, **Then** the kept text holds none of them, and nothing unencrypted is written.
2. **Given** a kept transcript past its expiry, **When** the song is opened, **Then** it is removed and the status line
   says how many transcripts were removed; music, versions and recorded exchanges stay.
3. **Given** the studio stays open past a transcript's expiry, **When** the hourly check runs, **Then** it is removed
   and the person is told the same way.
4. **Given** kept transcripts, **When** the song is exported as a portable archive with default options, **Then** the
   archive holds no transcript and no transcript setting.

---

### User Story 4 - Deleting a kept transcript changes no music (Priority: P2)

Deleting one or all kept transcripts in Tools > Transcripts removes only them.

**Independent Test**: Delete the kept transcript; the song's current version, its history and the recorded exchange
stay as they were.

**Acceptance Scenarios**:

1. **Given** a kept transcript, **When** the person deletes it, **Then** the song's current version and its history are
   unchanged and the recorded exchange (without text) stays.

---

### User Story 5 - The accepted score is tied to its session (Priority: P2)

When the person approves an AI change of the composer session, the stored score that was accepted is recorded with the
exchange that change came from, and with no other exchange. A change made by the offline engines links nothing.

**Independent Test**: With a paid exchange waiting unlinked, approve a change the offline engines made: no exchange is
linked. Then approve the change that came from the exchange: that exchange, and only it, names the accepted score's
fingerprint and version.

**Acceptance Scenarios**:

1. **Given** a staged change that came from a recorded exchange, **When** the person approves it, **Then** that exchange
   names the accepted score's fingerprint and version, and no other exchange does.
2. **Given** an unlinked recorded exchange and a staged change made by the offline engines, **When** the person approves
   the offline change, **Then** nothing is linked; the new version already names the offline engine (MG-834), and the
   approval itself is unchanged.
3. **Given** a staged change whose exchange is not known (see Known limits), **When** the person approves it, **Then**
   nothing is linked, the status line says the exchange it came from is not known, and the approval is unchanged.

### Edge Cases

- The song store cannot be opened for writing at the moment of an exchange: the answer is still shown; the missing
  record is counted and named in the studio's status, never retried by itself.
- Saving the transcript fails (too large, encryption fails, a transcript already exists for the exchange): the exchange
  record stays, the text is not kept, and the failure is named; nothing unencrypted is written.
- A failed or refused exchange is recorded (outcome failed or refused). When transcripts are on, its redacted request
  is kept, with the answer when there is one; with transcripts off nothing of it is kept (FR-003). An exchange with
  neither request nor answer text keeps no transcript.
- Retention changes apply to transcripts kept from then on; existing ones keep the expiry fixed when they were kept
  (MG-491 rule).
- No song open (a legacy project file): Tools > Transcripts says transcripts belong to song workspaces (unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every AI exchange of the studio's composer session and AI song flow MUST be recorded with the open song
  when this instance may write to it (the MG-490 record: fingerprints, tool names, usage, outcome; no text), whether
  transcripts are on or off. An instance that opened the song read-only records and keeps nothing (US1 AS3) and says
  so once on the status line.
- **FR-002**: When transcripts are on for the song, each recorded exchange MUST also keep its transcript: the request
  and answer redacted as MG-4171 redacts them (tool calls and tool results included), encrypted before writing, with
  the expiry from the song's transcript retention. Nothing unencrypted is ever written, also when encryption fails.
- **FR-003**: When transcripts are off, no transcript text MUST be kept, and no other file MUST receive it.
- **FR-004**: The MG-180 audit files MUST get no new writer.
- **FR-005**: With a song open (writable or read-only), Tools > Transcripts MUST open for that song; read-only shows the
  list without changes and says why.
- **FR-006**: An empty list MUST say why it is empty: transcripts are off; on but none kept yet (or expired or deleted);
  or this computer cannot encrypt transcripts.
- **FR-007**: Expired transcripts MUST be removed when a song is opened and at least once an hour while the studio
  runs; the person MUST be told how many were removed, and nothing else (music, versions, recorded exchanges) is touched.
- **FR-008**: A portable archive with default options (the export as started, without changing any option) MUST leave
  transcripts and their settings out (MG-491 rule, unchanged; asserted here).
- **FR-009**: Deleting kept transcripts MUST change no music, version, history or recorded exchange.
- **FR-010**: Approving a composer-session AI change MUST record the accepted score only on the exchange the approved
  change carries: the recorded exchange whose answer the change came from (for a tool loop, its last answer). It is
  never chosen by time or order ("the newest unlinked exchange" is not used). The accepted score is the score of the song
  version the approval created: its version id and its score fingerprint. A change made by the offline engines carries
  no exchange: nothing is linked, and its version names the offline engine (MG-834). A provider's change whose exchange
  is not known links nothing, and the status line says "The accepted score is not linked: the AI exchange this change
  came from is not known." The approval itself always proceeds unchanged.
- **FR-011**: A failure to record an exchange, keep its transcript or link an accepted score MUST NOT change the answer
  or the approval, MUST NOT be retried by itself and MUST be named to the person on the studio status line with its
  reason code.
- **FR-012**: No network use is added; the song store and the computer's own encryption are the only things written to.

### Key Entities

- **Recorded exchange**: the MG-490 row of one AI exchange in the song: session label, role, provider, fingerprints,
  usage, outcome, and optionally the accepted score's fingerprint and version.
- **Kept transcript**: the MG-491 encrypted redacted text of one recorded exchange, with its expiry.
- **Transcript setting**: per song, on or off (default off) and the retention in days.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With transcripts on, 1 AI exchange gives 1 recorded exchange, 1 kept transcript and 1 listed row.
- **SC-002**: With transcripts off, 1 AI exchange gives 1 recorded exchange, 0 kept transcripts, and the list names the
  reason.
- **SC-003**: 0 planted values appear in the decrypted kept text. The planted set is what the default privacy settings
  redact: a file path, an e-mail address and this computer's account name. On a computer that cannot encrypt
  transcripts nothing is kept (US2 AS4), so SC-003 is met there by 0 kept transcripts.
- **SC-004**: An expired transcript is gone after reopening the song, with a message naming 1 removed.
- **SC-005**: After deleting a kept transcript, the song's current version fingerprint and version count are unchanged.
- **SC-006**: After approving an offline change while a paid exchange waits, 0 recorded exchanges name a score; after
  approving the change that came from that exchange, exactly 1 does, and it is that exchange.

## Assumptions

- "Nothing is stored" in ledger AC-2 means no transcript text. The recorded exchange (fingerprints only) is stored with
  the song in both cases: it is the song's durable record of provider use (MG-490, with MG-485 spend) and is needed for
  AC-5. Reversible lead decision; the reader judging this id may rule otherwise.
- "Expires with the retention of MG-4173" means the same moments as MG-4173: removal at opening and hourly while
  running, with the person told what was removed. MG-4173's question before deleting files kept under an unconfirmed
  setting does not apply: no song transcript existed before this feature, and each one's expiry is fixed when it is
  kept, under the setting the person chose (MG-491). The retention value itself is the song's transcript retention set in
  Tools > Transcripts (MG-491/MG-492), not the Provider Studio's transcript folder setting.
- The fake provider of the tests is a scripted mock at the studio's chain-building seam; it is labelled a mock and is
  never a real model.
- Known limits of FR-010 (nothing is linked there): a change approved from a saved session after reopening (the saved
  proposals do not carry their exchange); a change from tool-loop turns replayed from an earlier run's records; a change
  made while the song had no record (read-only or legacy song). Lead decision 2026-12-22 (it replaces the earlier
  "newest unlinked exchange" rule, which could record an origin that was not true).
- Only composer-session approvals link an accepted score (FR-010); workbench previews and branch promotion are not AI
  exchanges of a session and are out of scope.
- Covered chains: the composer session and the AI song flow. Out of scope: the Provider Studio's status check (it keeps
  its own transcript folder, MG-179 and MG-4173), the workbench, the CLI and the MCP server.
- Transcripts can be encrypted on Windows only (the computer's own encryption). On Linux and macOS nothing is kept, and
  the list says that this computer cannot encrypt transcripts (US2 AS4); the recorded exchange is still stored.
