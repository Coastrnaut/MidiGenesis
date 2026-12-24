# Feature Specification: Outbound request guards (MG-1364, CAP-0078)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1364 "Privacy/provider: provider request (send preview, payload, egress), system: guard", six acceptance items with test names `backlog.cap_0078.ac01..ac06`.

## What already exists on main (verified, not new scope)

- Requests are redacted and capped by one provider wrapper; tool results included; listed personal terms become `[personal]` (MG-179, MG-660).
- Personal details in the free-text brief are flagged before sending (MG-3450).
- Rate limits, spend limits and overload never move to another account or provider (MG-493). Only 401/403 use the same-provider key-file account failover.
- Redirects and relay or tunnel hosts are refused by the host allowlist in every mode (MG-1358, tests `backlog.cap_0072.ac01_enforce_host_allowlist_redirect` and `provider.redirect_relay_all_paths`).
- Uncertain calls are never resent by the route (MG-341, api_verb_route `openCalls`).
- The product opens no listening socket; MCP runs over stdio.

This feature adds the checks the six acceptance items name. Where main already behaves as required, the item becomes a named test of the existing guard.

## Clarifications

### Session 2026-12-22

- Q: Where is the resend key kept? → A: as a new optional field on the call's open line in calls.jsonl, written before the first send; a line without it is never resendable by key (old route).
- Q: Which words count as tempo and mood words? → A: the fixed list in contracts/intent-words.md (tempo words, bpm numbers, mood words) used by the test and the conflict count; it is not a metric and adds no registry row.
- Q: Where is a role's payload declared? → A: next to the role's existing profile, in code; the default declaration is exactly the fields every role sends today, so no current request is refused.
- Q: Does the 401/403 account failover of MG-493 stay? → A: yes (owner-approved, gated); AC-5 applies to every other failure kind. Listed as a ruling to confirm.

### Session 2026-12-23

Independent reader's repairs (reader acc0, 2026-12-23), recorded as answers of this autonomous run.

- Q: Where is the tempo and mood word list written down? → A: contracts/intent-words.md lists every tempo and mood word
  (and the bpm number form); the code and the test read only that list (FR-004, SC-003).
- Q: Why is User Story 1 P1? → A: an uncertain request may already be billed, so a second send must be a person's
  single, recorded choice.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An uncertain request is resent only on purpose and only once (Priority: P1)

**Why this priority**: an uncertain request may already be billed, so a second send must be a person's single, recorded choice.

A request's outcome is unknown, for example the connection dropped after sending. The person may choose to resend it. The resend is allowed only after the local record of that call has been checked and shows it as uncertain, and only with the resend key that was saved before the first send. A second resend with the same key is refused.

**Independent Test**: an open call record plus a loopback provider. A resend without the key, or without the status check, is refused with nothing sent. A resend with the key sends one request linked to the original. Repeating it is refused.

**Acceptance Scenarios**:

1. **Given** an open (uncertain) call with a saved resend key, **When** the person resends with that key, **Then** one request is sent and linked to the original call.
2. **Given** the same key used again, **When** a resend is asked, **Then** it is refused and nothing is sent.
3. **Given** a resend with no key, or for a call whose record is closed (answered), **When** it is asked, **Then** it is refused before any send.

---

### User Story 2 - Every request matches the role's declared payload (Priority: P1)

**Why this priority**: a field nobody declared can carry the person's material to a provider without anyone seeing it.

Each role declares which request fields it may send, such as the system prompt, turns, tools and the score context. An audit compares every outgoing request with that declaration. Tool results are redacted and capped before they are sent.

**Independent Test**: a scripted role whose request carries one undeclared field fails the audit, and a declared-only request passes. A tool result holding a path and a key-like string is sent redacted and capped.

**Acceptance Scenarios**:

1. **Given** a role's declared fields, **When** a request carries an extra field, **Then** the audit refuses it before sending and names the field.
2. **Given** a tool result with a file path, an e-mail and a key-like string that is longer than the cap, **When** it is sent, **Then** all three are replaced and the length is within the cap.
3. **Given** the product's source, **When** the loopback guard runs, **Then** no listening socket is opened on any address other than loopback.

---

### User Story 3 - Personal words go, musical intent stays; no other account or relay (Priority: P2)

**Why this priority**: the guards for accounts and relays already exist; the brief words change only what a request asks for.

A brief such as "slow sad ballad for Maria at 70 bpm in Leeds" is redacted to remove the listed personal terms ("Maria", "Leeds"). The tempo and mood words ("slow", "sad", "ballad", "70 bpm") are kept. When a provider fails, no other account is used for that call, except the existing same-provider failover on 401 or 403. A base URL on a relay host is refused.

**Independent Test**: redaction of the planted brief keeps every tempo and mood word and removes every personal term. A 500, 429 or 402 with two accounts available uses only the first account. A relay base URL is refused (existing test).

**Acceptance Scenarios**:

1. **Given** personal terms that overlap no musical word, **When** the brief is redacted, **Then** every tempo and mood word in the planted list is still present.
2. **Given** a personal term that is also a mood word (for example "Joy"), **When** the brief is redacted, **Then** the term is removed and the case is reported as a conflict count, so the person sees it in the preview.
3. **Given** a provider failure other than 401 or 403, **When** a second account exists, **Then** it is not used.
4. **Given** a relay or tunnel base URL, **When** a request is prepared, **Then** it is refused before any connection.

### Edge Cases

- A stored call record without a resend key (older records) cannot be resent by key. It keeps the old route, which is no automatic resend, and the person starts a new request instead.
- A role with no declared payload uses the current default declaration, which is exactly what it sends today, so stored songs replay unchanged.
- Two resends with the same key at once: the `resend` line is written durably before the send, under the route's single writer, so the second request sees it and is refused.
- An empty tool result is sent as it is.
- A side channel, meaning DNS lookups for a hostname that is not on the allowlist, is covered by the allowlist check before resolution (existing), and is not new here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A resend of an uncertain call MUST require the call's saved resend key and a check that its record is still uncertain; each key MUST allow at most one resend; anything else is refused before sending. A resend MUST pass the same consent, cap and budget reservation as a first send and is recorded as a new call.
- **FR-002**: Each role MUST have a declared payload, the list of request fields it may send; every request MUST be audited against it before sending, and an extra field refuses the send and names that field.
- **FR-003**: Tool results MUST be redacted and capped before they are sent (existing). No product code MAY listen on an address other than loopback.
- **FR-004**: Brief redaction MUST keep the tempo and mood words of contracts/intent-words.md that are not listed personal terms, and MUST count each case where a listed personal term is also a musical word.
- **FR-005**: A provider failure other than 401 or 403 MUST NOT use another account (existing). 401 and 403 keep the same-provider failover of MG-493.
- **FR-006**: Relay, tunnel and unlisted hosts MUST be refused (existing).
- **FR-007**: No provider calls in tests. Loopback and scripted providers only, and they never count as real models.

### Key Entities

- **Resend key**: an optional field of the open call line, saved before the first send; used at most once (a closing line records its use).
- **Payload declaration**: per role, the request fields it may send.
- **Payload audit result**: pass, or the extra fields.

## Success Criteria *(mandatory)*

- **SC-001**: 0 requests sent in the three refused resend cases, and 1 in the keyed case.
- **SC-002**: The planted undeclared field is caught in 1 of 1 cases, and no declared-only request is refused.
- **SC-003**: 100% of the planted tempo and mood words (contracts/intent-words.md) survive redaction, and 0 listed personal terms remain.
- **SC-004**: 0 uses of a second account for a 429, 402 or 500.

## Proposed split (estimated over 3 hours)

- **MG-1364a**: US1, the keyed resend (AC-1). About 2.5 h.
- **MG-1364b**: US2, the payload declaration and audit, the tool-result case and the loopback guard (AC-2, AC-3). About 2.5 h.
- **MG-1364c**: US3, the brief words, the account and the relay tests (AC-4..AC-6), mostly tests of existing guards. About 1.5 h.

## Assumptions

- The provider offers no idempotency or status endpoint that the product uses. "Status checked first" therefore means checking the local call record, and the "idempotency key" is MidiGenesis's own resend key. Nothing new is sent to the provider.
- Consent before the first call and the no-silent-switch rule are unchanged.
- The overlap with MG-3914 (the studio asks before rerunning an uncertain factory cell) is limited to the factory UI; this feature is the route rule under it.
- G019 (request preview, agent-spec-3) owns the preview display. FR-004's conflict count is only made available to it.
- No metric registry rows. No GUI part.
