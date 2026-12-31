# Feature Specification: Offline silence, no timing text, key-check audit, egress events (MG-1367, CAP-0081)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1367 "Privacy/provider: provider request (send preview, payload, egress), system: measure", CAP-0081 with five criteria:
- AC-1: no network traffic or name lookups in any offline state. Fail mode: the traffic is checked only during generation.
- AC-2: no elapsed, remaining or allowance text in requests. Fail mode: the remaining budget is appended to the system prompt.
- AC-3: a failed key check leaves an audit entry.
- AC-4: every egress connection is recorded as an event. Fail mode: a polling check with gaps.
- AC-5: the call record names the sampling parameters, the weights checksum and the server version.

Tests are `backlog.cap_0081.ac01..ac05`.

## What already exists on main

- **AC-5 is implemented** by MG-1228, the provider call identity. Its code is on main; its ledger record is still open. Each provider call writes one record, before the send, that holds:
  - the sampler values (temperature, top_p, top_k, seed, max_tokens), each marked as sent or as the provider default;
  - the weights SHA-256, the runtime name and the runtime version (the server version), each known or unavailable with a reason;
  - the context length (MG-1693).
  The test is `ai.call_identity` (tests/ai/identity/identity.cmake). This feature adds only the AC-5 test name.
- Transport counters (MG-292) count every guarded transport call, every system name lookup and every network object. Studio tests read them at startup, during idle time and after settings edits.
- The network census (MG-3303) proves that only the guarded transport creates network objects, and that only its policy's lookup resolves names.
- Nothing yet walks the other offline states with those counters, such as offline generation, editing, saving, reopening, exporting and closing.
- A key check ("Test key" on the AI settings page) sends one request to the provider. It writes no audit entry today, whatever the result.
- Connections are counted but not recorded individually, so a short connection leaves no trace beyond the count.
- No program-built prompt text holds "elapsed", "remaining" or "allowance" today. Nothing yet keeps it that way.

## Clarifications

### Session 2026-12-22

- Q: How does the AC-2 rule live with MG-1371, which tells the model its remaining budget each turn? → A: MG-1371's budget line is off by default; while it is off, AC-2 holds for every request. When the person turns it on, the one budget line (tokens or calls, never time) is the only allowed match and is declared as its own payload category. This is recorded as a conflict for an owner ruling (the full review already noted "conflict 0081.2").
- Q: Where do the egress events live? → A: in a bounded in-process list (1000 events) that the studio's network status and the tests read; writing them to a file is a follow-up split, not in this feature.
- Q: Where is the key-check audit entry saved? → A: as its own session audit file ("key-check") through the existing audit store and its retention; with retention 0 it is kept in memory for the session only.

### Session 2026-12-25 (outside converge)

Lead decisions recorded as reversible defaults.

- Q: Does the studio save key checks to disk today? → A: No. The studio has no audit store and no retention setting, so each entry
  is kept in memory for the session (`saved` is false). The service can save entries when it is given a store. Turning that on,
  and the page's sentence that an entry was not saved (User Story 3, scenario 2), are new privacy behaviour and wording: they
  wait for the owner's yes.
- Q: What does the AC-2 scan cover? → A: Every catalogued prompt text, the plan, plan repair, long plan, brief, create, judge,
  critic, album and role comment requests, every request of a tool loop, and the tools each role offers. The quota tool for
  outside MCP clients says "calls remaining"; no role offers it, so the studio never sends it to a model.
- Q: Is AC-4 part of this delivery? → A: No. The engineering lead split it off on 2026-12-25: AC-4 (User Story 4, FR-004, SC-004
  and the egress event) becomes MG-4764, built on the per-call log that MG-1228 is adding, so that there is one log. MG-1367
  keeps AC-1, AC-2, AC-3 and AC-5. The ids stay here and are not reused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Offline really means silent, in every state (Priority: P1)

A person works offline. Through the whole session, nothing is sent and no name is looked up: on the start screen, after declining the AI offer, while generating offline, while editing, saving, reopening, exporting and closing.

**Independent Test**: an offscreen studio session walks the listed states with the offline provider. The transport counters stay unchanged from before the window opens to after it closes. The test also creates no network object.

**Acceptance Scenarios**:

1. **Given** the offline provider, **When** each listed state is entered in turn, **Then** the attempts, name lookups and network objects counted after every state equal those counted before startup.
2. **Given** the same walk with a planted network call in one state (a test-only hook makes one guarded request), **When** the test runs, **Then** it fails and names that state.

---

### User Story 2 - No timing text reaches the model (Priority: P1)

The program never adds elapsed time, time remaining or a time or spend allowance to anything it sends, unless the person has turned on the budget line of MG-1371 (see Clarifications).

**Independent Test**: requests built by the offline-testable song paths (plan, long plan outline, sentence brief) with a scripted provider are scanned. The system text, every turn and every tool result are checked for the whole words "elapsed", "remaining" and "allowance". None are found. A planted builder that appends "remaining budget: 900 tokens" to the system prompt is caught.

**Acceptance Scenarios**:

1. **Given** the recorded requests, **When** they are scanned, **Then** 0 matches are found.
2. **Given** the planted builder, **When** it is scanned, **Then** the match is reported with its place (system, turn n or tool result n).

---

### User Story 3 - A failed key check is on the record (Priority: P2)

A person presses "Test key" and the provider refuses the key, or the check fails another way. An audit entry records the attempt: when it happened, the provider kind, the result code and the HTTP status. It never records the key.

**Independent Test**: a scripted key tester returns `key.invalid` with status 401. After the check, the key-check audit holds one entry with that code and status, and the key's text appears nowhere in the entry's bytes. A successful check also adds one entry.

**Acceptance Scenarios**:

1. **Given** a refused key, **When** it is tested, **Then** one entry with `key.invalid` is recorded.
2. **Given** that the audit retention is 0 (not saved), **When** a key is tested, **Then** the entry is kept for the session and the page says it was not saved. Nothing is written to disk.
3. **Given** the planted fault (the record step skipped), **When** the test runs, **Then** it fails.

---

### User Story 4 - Every connection leaves an event (moved to MG-4764)

Not built or tested here. The text below is what MG-4764 starts from.

Each network object the guarded transport opens is recorded as an event at the moment it opens, and again when it ends. The events are not sampled by polling, so a connection of a few milliseconds is recorded like a long one.

**Independent Test**: requests to a loopback stand-in server include one that ends within 5 ms. Each request gives exactly one open event and one end event, with the destination host and port, the route purpose, the result and the duration. Each event's sequence number matches the network-object counter.

**Acceptance Scenarios**:

1. **Given** 5 back-to-back loopback requests, **When** they finish, **Then** 5 open events and 5 end events exist, with no gaps in the sequence.
2. **Given** a request the policy refuses, **When** it ends, **Then** no open event exists (nothing was opened). The refusal is counted as an attempt only.

---

### User Story 5 - The call record names the sampler and runtime (Priority: P3, existing)

This story is already on main (MG-1228). It is listed so the AC-5 test name has a home.

### Edge Cases

- The person's own sentence may contain "remaining". The AC-2 scan covers program-built text. The test sentence avoids the words, and the person's words are never altered.
- The Claude Code CLI route starts a separate program that makes its own connections. They are not counted (MG-3799), which the AC-4 events state ("not counted: external program").
- A key check that sends nothing (no key stored, a key in the wrong format, or no checker in this build) is recorded too, with its own code (`key.missing`, `key.invalid_format`, `key.no_tester`) and HTTP status 0.
- The egress event list is bounded at 1000 events. When it is full, the oldest are dropped and counted, so an overflow is visible.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In every listed offline state, the transport attempts, name lookups and network objects MUST NOT change.
- **FR-002**: Program-built request text MUST NOT contain the whole words "elapsed", "remaining" or "allowance" (case-insensitive). The only exception is the MG-1371 budget line, when the person turns it on.
- **FR-003**: Every key check MUST add one key-check audit entry (time, provider kind, code, HTTP status, no key). It is saved under the audit retention, or kept for the session when the retention is 0.
- **FR-004** (moved to MG-4764): Every network object the guarded transport opens MUST give one open event and one end event (sequence, time, destination host:port, route purpose, result code, duration). Events are recorded when they happen and never by polling.
- **FR-005**: AC-5 MUST be covered by the existing call identity record. The ledger test name points at it.
- **FR-006**: Stored audits and call-identity logs MUST read unchanged. The key-check entries are a new session of their own and change no existing record format.
- **FR-007**: Tests use scripted testers, loopback stand-ins and the offline provider only. They send nothing to a real provider and never count as real models.

### Key Entities

- **Key-check audit entry**: utc, provider_kind, code, http_status (0 when unknown or nothing was sent), saved.
- **Egress event** (moved to MG-4764): seq, utc, kind (open or end), host:port, purpose, result code, duration_ms (end only). The destination keeps only host and port: never user info, path, query, headers or body.

## Success Criteria *(mandatory)*

- **SC-001**: 0 counter changes across 8 of 8 offline states. The planted call is caught, 1 of 1.
- **SC-002**: 0 timing words in the recorded requests. The planted line is caught, 1 of 1.
- **SC-003**: 1 audit entry per key check, 3 of 3 cases (refused, ok, nothing sent). The key appears 0 times.
- **SC-004** (moved to MG-4764): Events equal network objects, 5 of 5, with no sequence gap. A connection that ends within 5 ms is recorded with a duration of 5 ms or less.

## Assumptions

- A packet capture at the operating-system level needs administrator rights and a capture driver, so it cannot run in CTest. The in-process counters together with the network census stand in for it, and that substitute is named. The real capture is a manual check for the owner (see the rulings needed).
- The eight offline states are: start screen, AI offer declined, offline generation, note editing, save, reopen, MIDI export, close.
- AC-4 is split off as MG-4764; the rest is one delivery.
- AC-3 touches the key check, which is in the same area as the provider-key group R7-G018 (agent-spec-3). It is kept here and flagged for the lead.
- No metric rows are added.
