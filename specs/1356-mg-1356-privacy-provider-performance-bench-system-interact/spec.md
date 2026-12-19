# Feature Specification: Provider latency excludes the key lookup

**Feature Branch**: `feat/g003-privacy` (group branch; spec folder `1356-mg-1356-privacy-provider-performance-bench-system-interact`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-1356 Privacy/provider: performance bench, system: interact. AC-1: start latency timer
after credential read: recorded latency excludes key lookup time. Test
backlog.cap_0070.ac01_start_latency_timer_after_credential [fail: Timer started before the credential read]."

## Context

Every provider request records how long it took: the audit record of the call (`latency_ms`) and the studio's connection
status ("answered in N ms", MG-590). The Claude adapter and the local compatible adapter read the API key from secure
storage inside the request, after those timers have started. A slow key lookup (an operating-system credential prompt,
a locked keychain, a slow secret service) is therefore reported as provider latency, which misleads the person and any
latency comparison between providers or models (role routing, MG-484).

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: documented defaults, no owner questions).

- Q: Is the key lookup removed from the figure, or reported separately as well? → A: removed from the latency figures;
  the lookup time itself is carried with the response for the timers only and is never written to the audit record, a
  log or the screen (it says nothing useful and could hint at storage state).
- Q: Which figures change? → A: the audit record's `latency_ms` and the provider chain's elapsed time shown in the
  studio status; the compatible adapter's own transport time already excludes the lookup and stays as it is.
- Q: When a request makes several attempts with different keys (account failover), what is excluded? → A: the lookup
  time of every attempt is excluded.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The recorded latency is the provider's time (Priority: P1)

A person sends a request through the Claude route while the key lookup is slow. The audit record and the studio status
report the time from after the key was read to the end of the answer, not the lookup.

**Why this priority**: it is the acceptance item.

**Independent Test**: a mock provider route on this computer only, with a key lookup slowed by a known amount and a fast
fake server; the recorded latency stays below the lookup delay.

**Acceptance Scenarios**:

1. **Given** a Claude route to a fake server on this computer whose key lookup takes 400 ms and whose answer takes under
   100 ms, **When** a request is sent through the audited route, **Then** the audit record's latency is below 400 ms and
   the studio status elapsed time is below 400 ms.
2. **Given** the same with the local compatible route and a slow token lookup, **Then** the same holds.
3. **Given** a planted route whose timer starts before the key read (the lookup time not excluded), **Then** the check
   fails (the recorded latency is at least 400 ms).

### User Story 2 - Failures after the key read are timed the same way (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a slow key lookup followed by a refused or failed request (for example the server answers 500), **Then** the
   recorded latency also excludes the lookup.
2. **Given** a request refused before any key read (no consent, offline, policy), **Then** nothing is excluded (the
   lookup time is 0).

### Edge Cases

- The key lookup returns no key: the request fails with `claude.credential_missing`; the lookup time is still excluded.
- A route that reads no key (mock, offline, CLI backend) reports a lookup time of 0.
- The exclusion never makes a latency negative (clamped at 0).

## Requirements *(mandatory)*

- **FR-001**: Each provider adapter that reads a key during a request MUST measure the time of that read and carry it
  with the request's result.
- **FR-002**: The audit record's latency MUST equal the measured request time minus the key lookup time (never below
  0).
- **FR-003**: The provider chain's elapsed time shown in the studio status MUST exclude the key lookup time the same way.
- **FR-004**: A decorator that makes several attempts in one request MUST exclude the lookup time of every attempt.
- **FR-005**: The lookup time MUST NOT be written to the audit record, a log, a transcript or the screen.
- **FR-006**: The check MUST use mocks and fake servers on this computer only; nothing leaves the computer and no real
  key is read.

### Key Entities

- **Request result**: gains the key lookup time (milliseconds, 0 when no key was read), used only by the timers.
- **Audit record latency**: unchanged field, new meaning documented: provider time excluding the key lookup.

## Success Criteria *(mandatory)*

- **SC-001**: With a 400 ms key lookup and a fake server answering in under 100 ms, the recorded latency is under 400 ms
  for both routes, in 100% of check runs.
- **SC-002**: The planted early-timer route fails the check.
- **SC-003**: Requests that read no key keep their recorded latency unchanged.

## Assumptions

- The audit record format stays the same (no new field), so earlier records keep their meaning apart from the excluded
  lookup.
- The Claude Code CLI backend reads no key itself (the CLI does), so it is out of scope.
