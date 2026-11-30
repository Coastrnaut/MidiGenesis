# Feature Specification: MG-180 Session audit and replay

**Feature Branch**: `main` (spec directory `180-mg-180-session-audit-and-replay`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-180 Session audit and replay: Record provider/model ID, request schema hash, tools, response hashes, usage and optionally encrypted transcript. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Redacted replay reproduces accepted score; network output nondeterminism documented. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals. Tests use 127.0.0.1 mock servers only; no real model is replayed.

- Q: Where in the provider chain is the recording wrapper placed, and which request does it hash? → A: Outermost (it sees the request the pipeline issues, before redaction); the request hash is over that request, and the stored transcript request is the redacted form. Replay computes the hash of the incoming request the same way, so divergence is detected even though stored text is redacted.
- Q: Is the response text redacted in the transcript, and what if redaction changes it? → A: Yes, with the MG-179 redaction; the record keeps the hash of the original response and a flag when the stored text differs; replay serves the stored text and reports "redaction altered recorded answer(s)" so the user knows the score may differ.
- Q: How is the encrypted file protected against tampering? → A: The Windows data protection facility authenticates its output; a modified blob fails to decrypt and loading returns `audit.decrypt_failed`; plain files carry a SHA-256 of the JSON body checked on load (`audit.integrity`).
- Q: Where are audit files stored and named? → A: In the per-user application data folder `audits/` as `<session-id>.mgaudit`; retention as MG-179 (0 = not saved).
- Q: How is "replay reproduces the accepted score" demonstrated? → A: An end-to-end test: a plan answer from a 127.0.0.1 mock is planned, composed with a fixed seed and written as MIDI (hash H, accepted); the audit with an encrypted transcript is saved and the mock destroyed; loading and replaying through the same pipeline produces MIDI with hash H and zero connections.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every provider call can be reviewed afterwards (Priority: P1)

For each session that used a model provider, MidiGenesis keeps an audit record per exchange: which
provider and model answered, whether it was a mock, a hash of the request's schema (tools and
output schema), the tool names offered, a hash of the request, a hash of the response, the stop
reason, the token usage and the failure code if any. The audit never contains keys, and contains
no prompt or answer text unless the user opted in to a transcript.

**Why this priority**: Threat T11 (remote calls and their cost cannot be attributed or reviewed)
plans this audit; it is the core of the feature.

**Independent Test**: A session of two requests to a local test server produces two records whose
provider, model, tool names, usage and response hashes match what was exchanged, and whose text
contains no key, path or personal term.

**Acceptance Scenarios**:

1. **Given** a session with tool definitions and an output schema, **When** it ends, **Then** each record has the provider id, model, the 64-hex schema hash, tool names, request and response hashes, usage and stop reason.
2. **Given** a failed request, **When** recorded, **Then** the record carries the failure code and no response hash.
3. **Given** the same tools and schema in two requests, **Then** their schema hashes are equal; a changed schema gives a different hash.
4. **Given** transcripts are not enabled, **Then** the audit holds hashes and counts only, no prompt or answer text.

---

### User Story 2 - Replay reproduces the accepted score offline (Priority: P1)

When the user accepts a score produced with a model, the audit records the score's hash. With a
transcript saved (redacted, optionally encrypted), the user can replay the session later without
any network: the recorded answers are fed back in order to the same deterministic pipeline, and the
resulting score is byte-identical to the accepted one. If the pipeline asks for something different
from what was recorded, replay stops with a "diverged" result instead of guessing.

**Why this priority**: Acceptance "Redacted replay reproduces accepted score".

**Independent Test**: A plan requested from a local test server is composed into MIDI and accepted;
the server is shut down; replay from the saved encrypted transcript yields the same MIDI bytes
(same hash); a different prompt during replay yields "diverged".

**Acceptance Scenarios**:

1. **Given** an accepted score and its saved transcript, **When** replayed with no network, **Then** the score hash equals the accepted hash.
2. **Given** a replay whose request differs from the recorded one, **Then** the replay fails with "replay diverged" and the record number.
3. **Given** more requests than recorded, **Then** replay fails with "replay exhausted".
4. **Given** an audit saved without a transcript, **Then** replay is refused with "no transcript" (hashes alone cannot reproduce answers).
5. **Given** redaction changed a recorded answer (it contained a path), **Then** the record is marked so and replay reports that the score may differ.

---

### User Story 3 - Saved sessions are private and expire (Priority: P2)

Audit files can be saved plain (hashes and counts only) or with the transcript encrypted for the
current Windows user, so another account on the machine or a copied file cannot read it. Saved
audits follow the same retention as transcripts (off by default, 1..365 days) and can be deleted.

**Why this priority**: "optionally encrypted transcript"; privacy rules of MG-179 apply.

**Independent Test**: An encrypted audit file does not contain the plan text or tool names in
plain form, loads back for the same user, and a tampered file is refused; purge removes files older
than the retention.

**Acceptance Scenarios**:

1. **Given** encryption on, **When** saved, **Then** the file does not contain any transcript text in readable form and loads back identically.
2. **Given** a corrupted or tampered file, **When** loaded, **Then** a typed error is returned, nothing is replayed.
3. **Given** retention 7 days, **When** purge runs, **Then** audits older than 7 days are deleted.

---

### User Story 4 - Users are told that live output varies (Priority: P2)

Every audit carries, and the documentation states, that a model's answer to the same request can
differ from call to call; only replay of a recorded transcript reproduces a session, re-sending
does not.

**Why this priority**: Acceptance "network output nondeterminism documented".

**Independent Test**: The audit JSON contains the nondeterminism note; the guide documents it.

### Edge Cases

- A provider without usage reporting: usage recorded as "not reported".
- Mock providers are recorded with `mock: true` and a replay is itself labeled as a replay (never as a real model).
- An audit from a newer format version is refused with a typed error.
- Very long sessions: the audit is capped at 1 000 records; further records are counted but not stored, and replay is refused for a truncated audit.
- Request id strings from providers are stored only after secret redaction.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A recording wrapper MUST create one audit record per provider exchange with: sequence, provider id, provider kind, mock flag, model, request schema hash, tool names, request hash, response hash (successful responses), stop reason, usage (or "not reported"), failure code, request id (secret-redacted).
- **FR-002**: Hashes MUST be SHA-256 over a canonical JSON form; the schema hash covers tool names, tool input schemas and the output schema; the request hash covers model, system, turns, max tokens and the schema hash; the response hash covers text, tool calls and stop reason.
- **FR-003**: When transcripts are enabled, the redacted request and the redacted response (text, tool calls, stop reason, usage) MUST be stored with the record, together with a flag telling whether redaction changed the response.
- **FR-004**: The audit MUST record the accepted score hash when the user accepts a result.
- **FR-005**: Replay MUST serve recorded responses in order, verify each incoming request hash against the record, and fail typed on divergence, exhaustion, missing transcript or truncated audit; a replay provider MUST identify itself as a replay and never as a real model.
- **FR-006**: Audits MUST serialise to a versioned JSON document and load back losslessly; unknown newer versions MUST be refused.
- **FR-007**: Audit files MUST be saveable plain or with the content encrypted for the current Windows user; loading verifies integrity and fails typed on tampering.
- **FR-008**: Audit files MUST follow the MG-179 retention (0 = not saved, 1..365 days) and be deletable.
- **FR-009**: Every audit and the user guide MUST state that network model output is nondeterministic and only recorded-transcript replay reproduces a session.
- **FR-010**: Threat T11 "Session audit log with replay" MUST cite the passing tests.

### Key Entities

- **Audit record**: the fields of FR-001 plus optional transcript (redacted request text, response text, tool calls, stop reason, usage, redaction-altered flag).
- **Session audit**: format version, session id, application version, created time, nondeterminism note, records, record cap/overflow count, transcript-included flag, accepted score hash.
- **Replay result**: responses served, divergence/exhaustion information.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Replay of a saved (encrypted) transcript reproduces the accepted score byte-for-byte (equal SHA-256) with zero network connections.
- **SC-002**: 100% of divergent replays stop with a typed failure naming the record.
- **SC-003**: Audit files contain 0 occurrences of the key, seeded paths or personal terms; encrypted files contain 0 readable transcript strings.
- **SC-004**: Hash fields are 64 lowercase hex characters and stable across runs for identical inputs.

## Assumptions

- The deterministic pipeline (plan parsing, composition and MIDI writing with a fixed seed) is byte-reproducible (constitution II); only the provider answer varies, which is why recording it suffices.
- Encryption uses the Windows per-user data protection facility (no keys managed by MidiGenesis); files are therefore readable only by the same Windows user on the same machine (documented limitation).
- Non-goals: provider-side request logs, cross-machine replay of encrypted files, cost reconstruction beyond MG-176's ledger, GUI audit browser (service API only).
