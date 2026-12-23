# Feature Specification: The session audit redacts tool calls and says when it redacted anything (MG-4171 part A)

**Feature Branch**: `fix/mg-4171-session-audit`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4171 (random re-check of MG-180, 2026-12-22). Ledger acceptance: AC-1 decide by reading whether a later
feature already covers a reachable session audit, and name it; AC-2 where none does, the person can switch the audit on
(off by default), see its files, delete them, and its retention applies; AC-3 tool calls and results are redacted like
text, and the flag is true when anything was redacted (planted fault: the flag compares the text only); AC-4 without the
switch no file is written.

## AC-1 decision (by reading main at 9562ff2ffb)

No later feature makes the session audit reachable for the person:
- MG-490 (workspace provider audit rows) is added to a provider chain only when the chain's options carry a persistent
  audit port (src/qt/provider_factory.cpp:422-432); no product code sets one.
- The opt-in audit transcript (MG-180 FR-003) is switched on only by the `auditTranscript` option
  (src/qt/provider_factory.cpp:440-441); no product code sets it.
- MG-491 (encrypted workspace transcripts) has no writer in the product (no call of TranscriptVault::save,
  src/workspace/transcripts.cpp:54, in src/), so MG-492's Tools > Transcripts lists an empty
  vault.
- MG-180's audit file store (save, purge, delete) and the accepted score hash (AuditStore, src/qt/auditstore.cpp:105, 127,
  137 and 142; markAccepted, src/ai/consent/audit.cpp:116,
  line 137 since this feature) have no caller in src/.

**Split (proposed, reversible lead decision under the standing rule)**: this part A carries AC-1 (this section), AC-3 and
AC-4. Part B carries AC-2 and the accepted score hash, because it needs a ruling on which store the person's audit lives
in, given by the lead: the MG-490 workspace rows (one durable store for the song, Round 3 rule) or the MG-180 audit files. Part B is not
built here. The lead has ruled since: the store is MG-490's workspace rows, and part B is MG-4207.

## Clarifications

### Session 2026-12-22

Autonomous run: documented, reversible defaults (lead decision under the standing rule), not owner approvals.

- Q: How are tool calls and tool results written into the kept request text? → A: After their turn's line, one
  indented line each: `  tool_call <name> <id>: <redacted input as compact JSON>` and
  `  tool_result <id>: <redacted content>` (with ` (error)` after the id for an error result).
- Q: Are the answer's thinking blocks kept? → A: No. They are never logged, hashed or written (MG-1214); unchanged.
- Q: What does a replay serve for a redacted tool call? → A: The redacted input, as it already serves the redacted
  text; the flag (FR-003) makes the replay say its answers may differ.

### Session 2026-12-23

After an independent reader's finding. Autonomous run: reversible defaults, not owner approvals.

- Q: Which redaction does a kept tool call input get? → A: The one the send path already applies to a tool call input
  (MG-660), shared, with no copy of its own: string values are redacted as text, and a value under a credential name is
  taken out whole. The kept input therefore equals what the send path would send of it (track names aside: the send path
  withholds them in a step of its own).
- Q: What is a credential name? → A: The send path's list, compared without case, `_` and `-`: x-api-key, api_key,
  access_token, refresh_token, auth_token, api_token, id_token, bearer_token, session_token, password, passwd, secret,
  client_secret, authorization. A plain `token` is a revision token of the product and stays.
- Q: What is kept for a number, list or object under a credential name? → A: `[secret]`, as for text. Only null stays.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tool calls in a kept transcript hold no private text (Priority: P1)

When the audit transcript is on, a model answer that calls a tool with a file path, an e-mail address, a key or a
person's name in its input is kept with those values redacted, the same way the answer's text is redacted.

**Why this priority**: The planted fault: today tool call inputs are kept exactly as the model sent them.

**Independent Test**: A scripted answer calls a tool with a path and a personal name inside its input (in a nested
string and in an array). The kept transcript holds neither; the tool name and the structure of the input stay.

**Acceptance Scenarios**:

1. **Given** the transcript is on, **When** an answer's tool call input holds a path and a personal name, **Then** the
   kept tool call holds the redaction markers instead, at the same places, and the tool name and id are unchanged.
2. **Given** the transcript is on, **When** a request sends back an earlier tool call and its result holding a path,
   **Then** the kept request text shows that tool call and result, redacted.
3. **Given** the transcript is on, **When** nothing in the exchange needed redaction, **Then** the kept tool calls equal
   the answer's tool calls exactly.
4. **Given** the transcript is on, **When** a tool call input holds `{"password": "..."}` or another credential name, at
   any depth, **Then** the kept tool call and the kept request line hold `[secret]` for it, and the flag is true when
   the answer held it.

---

### User Story 2 - The redaction flag is true when anything a replay serves was redacted (Priority: P1)

The kept transcript's flag says whether redaction changed anything a replay serves back: the answer's text or its tool
calls. The request is never served back; its redaction shows in the kept request text by its markers.

**Why this priority**: The planted fault: today the flag looks at the answer's text only, so a redacted tool call leaves
it false and a replay that serves the redacted tool call says nothing.

**Independent Test**: Four exchanges: redaction only in the answer text, only in a tool call input, only in the request,
and nowhere. The flag is true, true, false, false.

**Acceptance Scenarios**:

1. **Given** redaction changed only a tool call input, **When** the exchange is kept, **Then** the flag is true.
2. **Given** redaction changed only the request, **When** the exchange is kept, **Then** the flag is false and the kept
   request text holds the redaction markers.
3. **Given** nothing was redacted, **When** the exchange is kept, **Then** the flag is false.
4. **Given** a kept exchange with the flag true, **When** it is replayed, **Then** the replay reports that its answers
   may differ from the original (unchanged MG-180 behaviour, now also for tool calls).

---

### User Story 3 - Without the switch, nothing is kept (Priority: P2)

With the audit transcript off (the default), no request or answer text and no tool call input is kept, and no audit
file is written by the product.

**Why this priority**: Ledger AC-4; it holds today and must stay true after this change.

**Independent Test**: With the transcript off, an exchange whose request, answer and tool call input hold planted
values leaves no planted value anywhere in the serialised audit; no audit file appears.

**Acceptance Scenarios**:

1. **Given** the transcript is off, **When** an answer with a tool call is recorded, **Then** the record has no
   transcript and the serialised audit holds none of the planted values.

### Edge Cases

- A tool call input that is not an object (an array, a string, a number or null) is redacted value by value in the same
  way; null stays unchanged, and so do numbers and booleans except under a credential name (FR-001).
- A value already replaced by `[secret]` is not changed again and does not set the flag.
- A tool call kept in clear by a build from before this rule is never rewritten; the file stays readable.
- Object keys are kept as sent; only values are redacted. Residual risk: a model could put private text in an
  invented key. Keys normally come from the tool's declared input fields, so this is accepted and named here.
- A tool result marked as an error is kept with its error mark, redacted.
- The request and response hashes are computed from what was sent and received, not from the redacted copy, so they do
  not change.
- An audit written before this change reads back unchanged; its flag keeps the value it was written with.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the audit transcript is on, each kept tool call input MUST be redacted by the same rule that the send
  path applies to a tool call input (one shared rule, no second one): every string value, at any depth, gets the same
  text redaction as the answer's text, and every value under a credential name (Clarifications, 2026-12-23), of any
  type except null, becomes `[secret]`. Tool names, tool call ids, object keys and all other non-string values MUST stay
  unchanged.
- **FR-002**: When the audit transcript is on, the kept request text MUST also list each tool call and each tool result
  sent in the request turns, redacted the same way, in the line form of the Clarifications (a tool result keeps
  its error mark).
- **FR-003**: The kept transcript's redaction flag MUST be true when redaction changed any part a replay serves back:
  the answer's text or any kept tool call input; and false otherwise. "Changed" means the kept part differs from the
  same part as received. Redaction of the request does not set the flag (see Assumptions).
- **FR-004**: With the audit transcript off, no request text, answer text, tool call input or tool result MUST be kept
  in the audit (unchanged MG-180 rule).
- **FR-005**: Request, response and schema hashes MUST stay computed from the exchange as sent and received.
- **FR-006**: The audit's recorded field list and format version MUST stay unchanged, so audits written before still
  read back unchanged.
- **FR-007**: The recorder MUST stay free of the user interface layer and the network.

### Key Entities

- **Audit transcript**: the kept, redacted request text, answer text, tool calls, stop reason, usage and the redaction
  flag of one exchange.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 planted values (path, e-mail, key, personal name, a value under each credential name) appear in kept tool
  calls, the kept request text or the saved audit file of the test exchanges.
- **SC-002**: The flag is correct in 4 of 4 planted cases (answer only: true, tool call only: true, request only:
  false, none: false).
- **SC-003**: With the transcript off, 0 planted values appear in the serialised audit.
- **SC-004**: Every existing audit and replay assertion keeps its expected value (hashes, field list, replay output for
  exchanges without redaction): the cases of `test_audit`, `test_audit_replay` and the replay case of the studio provider
  CLI check.

## Assumptions

- "Results" in the ledger's AC-3 are the tool results the request sends back to the model; they are kept in the request
  text.
- AC-3 says the flag is true "when anything was redacted". The flag's documented meaning (MG-180) is that a replay may
  not reproduce the original answer, and test_audit_replay asserts it stays false for a request holding a name and a
  path whose answer replays byte-identically. Setting it for request redaction would make every replay of such a
  session warn falsely. So the flag covers everything a replay serves (answer text and tool calls, which the planted
  fault missed), and request redaction stays visible through its markers in the kept request text. Reversible lead
  decision, analysis finding A1; the reader judging this id may rule otherwise.
- Part B (AC-2 and the accepted score hash) is a separate split; see the AC-1 decision.
