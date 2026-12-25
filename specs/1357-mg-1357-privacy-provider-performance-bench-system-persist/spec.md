# Feature Specification: Provider calls record connection setup and time to first byte apart from total time (MG-1357)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1357-mg-1357-privacy-provider-performance-bench-system-persist`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1357 Privacy/provider: performance bench, system: persist (source CAP-0071, unit R-IDEA-11104; nearest
MG-106; merged into CAP-0040 in review and kept), started under owner decisions 311 and 323. AC-1: record time first
byte separately: TTFB and connection setup logged apart from total time. Test
`backlog.cap_0071.ac01_record_time_first_byte_separately` [fail: Only total wall time logged]. Extends MG-1356.

## Context

Each provider call's audit record holds one figure, `latency_ms`: the whole time of the call (since MG-1356 without the
key lookup). That one figure cannot tell apart three different slow cases: a slow connection (name lookup, TCP and TLS
set-up), a model that thinks for a long time before its first byte, and a long answer that streams slowly. Latency
comparisons between providers, models and routes (MG-484 role routing, research latency tables) therefore mix network
set-up with model time. The system should persist, for every call that reached the network, the connection set-up time
and the time to first byte beside the total.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Where are the new figures persisted? → A: In the session audit record, as two optional fields `connect_ms` and
  `first_byte_ms` beside `latency_ms`, written only when measured. Older records and records of calls that never reached
  the network (refused, mock, replay, offline, CLI backend) carry neither; older audits read exactly as before.
- Q: What exactly is measured? → A: From the moment the transport starts the request (after the network policy and
  address checks, and after the key lookup that MG-1356 already excludes): `connect_ms` until the connection is ready to
  carry the request (TCP connected, and TLS finished for HTTPS; where the connect moment itself is not observable, the
  first moment the connection accepts request bytes, which is at most a few milliseconds later); `first_byte_ms` until the first byte of the response
  (status line or headers) arrives. Both are measured on the same clock as the total; so connect_ms <= first_byte_ms <=
  the transport's total time.
- Q: Which routes? → A: Every request that goes through the guarded transport: the Claude route and the local
  compatible route (both their HTTPS and plain loopback paths). The Claude Code CLI backend has no HTTP connection of
  its own and records neither.
- Q: When the connection is reused (keep-alive) and no set-up happens? → A: `connect_ms` is 0 and recorded; the reuse is
  not otherwise flagged.
- Q: What if the call fails before the first byte (timeout, refused connection)? → A: `connect_ms` is recorded when the
  connection was set up; `first_byte_ms` is omitted (never 0) when no byte arrived.
- Q: Are the figures shown anywhere else? → A: Not in this item. The per-call cost and usage summary (its `millis`
  column) and the studio audit view stay as they are; showing the two figures there is a follow-up (CLI summary: new
  id; studio window: GUI split). The figures are numbers only: no host, address or content is added to the record.

### Session 2026-12-22 (clarify pass)

- Q: Do the new fields change any hash or the reproducibility manifest? → A: No. They are left out of the request,
  response and schema hashes and out of the MG-106 manifest, like `latency_ms`.
- Q: Does adding the fields change the audit format version? → A: No; the format stays 2 and the fields join the
  optional-field list (as `requested_model`), so readers that ignore unknown fields are unaffected.
- Q: Which attempt's figures does a decorator that sends several times record? → A: The attempt whose answer is
  returned (the last one); figures of earlier attempts are not kept separately.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A slow first byte is told apart from a slow connection (Priority: P1)

A person compares two provider calls. One took long because the model answered late; the audit record shows a short
connection set-up and a long time to first byte, apart from the total.

**Why this priority**: it is the acceptance item.

**Independent Test**: a fake provider server on this computer that waits a known time before answering; a real request
through the audited Claude route; read the record.

**Acceptance Scenarios**:

1. **Given** a fake server on 127.0.0.1 that waits 400 ms before sending its first byte and then answers at once,
   **When** a request is sent through the audited Claude route, **Then** the record has `connect_ms` below 400,
   `first_byte_ms` of at least 400, and `latency_ms` at least `first_byte_ms`.
2. **Given** a fake server that sends its first byte at once and then streams the rest over 400 ms, **Then**
   `first_byte_ms` is below 400 while `latency_ms` is at least 400.
3. **Given** the same with the local compatible route, **Then** the same holds.
4. **Given** a planted route that records only the total wall time, **When** the check runs, **Then** it fails (the
   record has no `connect_ms` or `first_byte_ms`).

---

### User Story 2 - Records without a network call stay as they were (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a request refused before any connection (no consent, offline mode, policy), **Then** the record has neither
   field.
2. **Given** a mock or replay provider, **Then** the record has neither field.
3. **Given** an audit file written before this feature, **When** it is read and written again, **Then** its records are
   byte-identical (no new fields appear).
4. **Given** a connection that times out before any byte, **Then** `connect_ms` is present only if the connection was
   set up, and `first_byte_ms` is absent.

### Edge Cases

- Connection reused: `connect_ms` is 0.
- A request with several attempts (account failover, retry in the budget decorator): the record of the call carries the
  figures of the attempt whose answer was returned (the last one); the earlier attempts' times stay in the total as today.
- Clock order: if measurement ever gives connect_ms > first_byte_ms, both are clamped to keep connect_ms <= first_byte_ms
  <= total; values are never negative.
- The key lookup stays excluded from every figure (MG-1356).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The guarded transport MUST measure, for each request it starts, the connection set-up time and the time to
  the first response byte, on the same clock as its total time.
- **FR-002**: The provider result MUST carry both figures from the transport to the audit wrapper (unset when not
  measured).
- **FR-003**: The audit record MUST persist them as optional fields `connect_ms` and `first_byte_ms` beside `latency_ms`,
  written only when measured, numbers only.
- **FR-004**: Records of calls that never reached the network, and older records, MUST stay byte-identical to the
  predecessor (no new field appears). The older-audit check compares the second write with the first, not with the fixture
  file: the first write already adds the long-standing defaults of earlier features. That no new field appears is checked by
  name.
- **FR-005**: The figures MUST satisfy 0 <= connect_ms <= first_byte_ms <= latency_ms; the key lookup stays out of all
  three (MG-1356 rule kept).
- **FR-006**: The documented list of optional audit record fields MUST include the two new fields.
- **FR-007**: The check MUST use fake servers on 127.0.0.1 only, fake keys and MG_NO_LIVE_CALLS=1; nothing leaves the
  computer, no real model is reached, no request is resent.
- **FR-008**: The check MUST be registered as `backlog.cap_0071.ac01_record_time_first_byte_separately` and MUST fail on
  a planted route that records only the total.
- **FR-009**: The new fields MUST NOT enter the request, response or schema hashes or the reproducibility manifest.

### Key Entities

- **Transport timing**: connection set-up time and time to first byte of one request.
- **Audit record**: the existing per-call record, gaining two optional numeric fields.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a 400 ms delay before the first byte, the recorded time to first byte is at least 400 ms and the
  connection set-up below 400 ms, on both routes.
- **SC-002**: With a fast first byte and a 400 ms stream, the recorded time to first byte is below 400 ms and the total at
  least 400 ms.
- **SC-003**: 100% of records of calls without a network attempt, and of older audits read and written again, are
  unchanged.
- **SC-004**: The planted total-only route fails the check in 100% of runs.

## Assumptions

- The MG-1356 key-lookup exclusion is in place (passed) and stays as it is.
- The audit format version stays 2: the new fields are optional like `requested_model`.

## Dependencies

- MG-1356 (latency without key lookup), MG-180 audit format 2, MG-168 guarded transport, MG-175 streaming, MG-106
  reproducibility manifest (nearest; unchanged).
