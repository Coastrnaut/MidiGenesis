# Feature Specification: MG-179 Privacy and retention

**Feature Branch**: `main` (spec directory `179-mg-179-privacy-and-retention`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-179 Privacy and retention: Minimize transmitted score context, redact paths/metadata, disclose provider retention terms. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Payload preview and local-only mode test; no telemetry. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Where do the personal terms come from (the user's name, computer name)? → A: The Qt layer supplies the current Windows user name and computer name automatically, plus any terms the user lists; the core redaction takes them as input and never reads the environment itself.
- Q: Which parts of a request are redacted: system prompt, conversation turns, tool descriptions, schemas? → A: System prompt and every turn are redacted and capped; tool names/descriptions and JSON schemas are product-authored constants and are scanned for secrets/paths too (counted) but never truncated.
- Q: Is the title share flag remembered per project? → A: No; it is part of the privacy policy passed per request (default off); persistence of the choice belongs to provider settings (MG-172).
- Q: Where are transcripts stored and in what form? → A: In a per-user application data folder `transcripts/` as one JSON file per session (`<session-id>.json`), redacted text only; MG-180 adds optional encryption.
- Q: How is "no telemetry" checked automatically? → A: A test scans `src/` for network client classes and Windows HTTP APIs and requires that only `src/qt/llm.cpp` contains them; the existing MG-144 surface check stays in place.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Only the music leaves the machine (Priority: P1)

When MidiGenesis sends a request to a model provider, the score context it includes is a minimal
musical summary: tempo, key, meter, sections, chords, track roles and note statistics. The song
title, track names, project metadata (author, comments, file locations) and anything that looks like
a file path, an e-mail address, a personal name the user listed, or a secret is removed or replaced
by a neutral placeholder before the request leaves the application, and the summary is capped in
size. This happens for every provider request, not only when the user remembers to check.

**Why this priority**: Minimising transmitted context is the feature's core; it is the planned
mitigation of threat T10 ("minimised retained payloads").

**Independent Test**: A score whose title, track names and metadata contain a Windows path, an
e-mail address, the user's name and a key-like string is summarised and sent to a local test
server; none of these strings reach the server, the placeholders do, and the musical facts
(tempo, key, sections, roles) are present.

**Acceptance Scenarios**:

1. **Given** a score titled with a personal name and metadata holding a file path, **When** its context is prepared, **Then** neither appears and the musical summary is complete.
2. **Given** a prompt the user typed that contains `C:\Users\alex\Music\demo.mid`, an e-mail and a key-like token, **When** it is sent, **Then** the server receives `[path]`, `[email]` and `[secret]` instead.
3. **Given** the user explicitly allows the title to be shared, **When** context is prepared, **Then** the title is included (still scrubbed of paths, e-mails and secrets).
4. **Given** a summary longer than the cap, **When** it is prepared, **Then** it is truncated at the cap and marked as truncated.

---

### User Story 2 - See exactly what would be sent (Priority: P1)

Before anything is sent, the user can open a payload preview: the destination, the provider and
model, whether the data leaves this computer, the redaction counts, and the exact request body that
would be transmitted (credentials shown only as a fixed marker). The preview is produced by the same
code path as the real request, so what the user sees is byte-for-byte what is sent.

**Why this priority**: Acceptance "payload preview".

**Independent Test**: For both provider kinds, the preview body equals the body received by a local
test server for the same request; the preview contains no key and shows "[REDACTED]" for the
authorization header.

**Acceptance Scenarios**:

1. **Given** a request, **When** the preview is produced and the request is then sent, **Then** the previewed body and the received body are identical.
2. **Given** a Claude configuration with a key, **When** previewed, **Then** the key does not appear anywhere in the preview.
3. **Given** a loopback endpoint, **When** previewed, **Then** it says the data stays on this computer; for a remote endpoint it names the destination host.

---

### User Story 3 - Know what the provider keeps, and what MidiGenesis keeps (Priority: P2)

Next to the preview and consent, the user sees a short retention disclosure for the provider kind:
for Claude, what the provider's documentation states about retention (with the source and the date
it was checked); for a local server, that the data stays on this computer under that server's own
settings; for other remote compatible servers, that MidiGenesis cannot know their retention. On
the MidiGenesis side, stored transcripts are off by default; if the user enables them, they are
redacted, kept for a configurable number of days, and can be deleted per session or all at once.

**Why this priority**: Acceptance "disclose provider retention terms"; configurable local retention
with deletion is required by the project rules.

**Independent Test**: Disclosure texts contain the verified facts and the source; a transcript store
with 7-day retention purges an 8-day-old entry and keeps a 1-day-old one; "delete all" leaves no
transcript files; with retention off nothing is written.

**Acceptance Scenarios**:

1. **Given** retention set to 0 days (default), **When** a session ends, **Then** no transcript file exists.
2. **Given** retention 7 days, **When** purge runs, **Then** entries older than 7 days are deleted and newer ones kept.
3. **Given** stored transcripts, **When** the user deletes all, **Then** the transcript directory holds no transcript files.
4. **Given** stored transcripts, **Then** they contain no paths, e-mails, listed names or secrets that were in the original prompts.

---

### User Story 4 - Local-only means local, and nothing phones home (Priority: P1)

With the network mode "local only", requests go only to servers on this computer; a remote provider
is refused before any connection, including in the preview ("would be refused"). MidiGenesis has no
telemetry: no component other than the guarded provider transport opens network connections, and
nothing is sent when no provider is used.

**Why this priority**: Acceptance "local-only mode test; no telemetry".

**Independent Test**: In local-only mode, a Claude request is refused with zero connections while a
loopback request succeeds; a source scan proves the only network client code is the guarded
transport.

**Acceptance Scenarios**:

1. **Given** local-only mode, **When** a Claude request is attempted, **Then** it is refused before connecting and the preview reports the refusal.
2. **Given** the application source, **When** scanned, **Then** network client classes appear only in the guarded transport file.

### Edge Cases

- Paths in many forms: `C:\...`, `C:/...`, `\\server\share\...`, `/home/...`, `/Users/...`, `file:///...`, `~/...` -> `[path]`.
- E-mail addresses -> `[email]`; key-like tokens (`sk-ant-...`, `Bearer <token>`, `x-api-key: ...`) and explicitly listed secrets -> `[secret]`.
- Personal terms the user listed (for example their name or computer name) are replaced case-insensitively as whole words -> `[personal]`; terms shorter than 3 characters are ignored to avoid destroying music text.
- Musical text such as "C/G" (slash chords), "I/V", "4/4" is not mistaken for a path.
- Redaction is idempotent: redacting twice gives the same result.
- Transcript directory missing or unwritable: a typed error, the request itself is unaffected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST produce a minimal score context for providers that excludes title, track names and metadata by default, includes musical facts only, and is capped (default 8 000 characters) with a truncation marker.
- **FR-002**: Every outgoing provider request MUST pass through redaction of paths, e-mail addresses, key-like secrets, explicitly listed secrets and listed personal terms, with counts per category.
- **FR-002a**: The Qt layer MUST add the Windows user name and computer name to the personal terms automatically; system prompt and turns are redacted and capped, tool descriptions and schemas are redacted but not truncated.
- **FR-003**: Redaction MUST be applied by a provider wrapper so no caller can bypass it by forgetting a step.
- **FR-004**: A payload preview MUST show destination (or "this computer"), provider, model, the redaction counts and the exact body built by the same code as the real request; credential headers MUST be shown only as `[REDACTED]`.
- **FR-005**: Retention disclosures MUST exist for Claude (verified facts with source URL and check date), local servers, remote compatible servers and offline.
- **FR-006**: Stored transcripts MUST be off by default (0 days); when enabled (1..365 days) they hold only redacted content, are purged when older than the retention, and can be deleted per session or entirely.
- **FR-007**: In local-only mode remote providers MUST be refused before any connection, and the preview MUST report the refusal reason.
- **FR-008**: No component except the guarded provider transport MUST contain network client code (no telemetry); this is checked automatically.
- **FR-009**: Threat T10 "Redacted logs and minimised retained payloads" MUST cite the passing tests.

### Key Entities

- **Privacy policy**: share-title flag, share-track-names flag, context cap, extra secrets, personal terms.
- **Redaction report**: counts of paths, e-mails, secrets, personal terms; characters before/after; truncated flag.
- **Payload preview**: destination label, leaves-this-computer flag, provider, model, policy decision, header names with redacted values, body bytes, redaction report, retention disclosure.
- **Transcript entry**: session id, timestamp, provider, model, redacted request text, redacted response text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 of the seeded private strings (path, e-mail, name, key, title, track name, metadata value) reach the test server.
- **SC-002**: Preview body and transmitted body are byte-identical for both provider kinds.
- **SC-003**: In local-only mode, remote attempts make 0 connections.
- **SC-004**: Transcript purge keeps exactly the entries within the retention window; delete-all leaves 0 transcript files.
- **SC-005**: The source scan finds network client code in exactly one file (the guarded transport).

## Assumptions

- Claude retention facts verified on 2026-11-30 from the official "API and data retention" page (research.md): retained data is not used for training without express permission; prompts and outputs are not retained by default except for designated Covered Models (30 days); flagged content may be retained up to 2 years; zero-data-retention arrangements exist. The disclosure quotes these with the source and date and says terms may change and depend on the user's own arrangement.
- MidiGenesis never sends audio, project files, file names or the API key in a prompt; the minimal context is musical summary text.
- Non-goals: legal advice, provider-side deletion requests, encryption of stored transcripts (MG-180), a GUI preview dialog (the preview service is the contract; MG-172 owns provider settings UI).
