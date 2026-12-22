# Feature Specification: Pace provider calls from the rate-limit headers (MG-1369, CAP-0083)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1369, AC-1 "pace provider call rate limit header": every wait is logged, and a 429 stops the run with no resend and no key switch. The fail mode is a fixed sleep that ignores the headers. Test `backlog.cap_0083.ac01_pace_provider_call_rate_limit_header`. The full review merged it into CAP-0077 (MG-1363) and kept it, so it touches the same send loop as MG-1363.

## What already exists on main

- The budget layer has a local pace: a requests-per-minute limit the person sets, off by default. It waits on its own count and ignores what the provider says.
- After a 429, the budget layer resends up to its retry limit (default 2), using the provider's `retry-after` when it is given and a fixed 1 s when not (MG-176/177).
- The key ring never switches keys on a 429. It switches only on 401/403 (owner rule, MG-493).
- The provider's rate-limit headers on successful replies are not read. These are the remaining requests and tokens and their reset times (`anthropic-ratelimit-*` from Claude, `x-ratelimit-*` from compatible servers).
- MG-1363 (spec ahead, not built) adds an optional hold after a 429 and logs the hold wait. This feature shares its send loop and log line, and should be built in the same group.

## Clarifications

### Session 2026-12-22

- Q: Where does the person turn header pacing on? → A: A new budget limit beside the existing requests-per-minute pace, off by default. A stored limit set without it reads as off.
- Q: What is "the longest allowed wait" in FR-004? → A: The existing longest retry wait (default 60 s, at most 1 hour), so one limit caps both kinds of wait.
- Q: With header pacing on, does the existing rate-limit retry count still apply? → A: No. With header pacing on, a 429 is never retried (FR-005), whatever the retry count says. MG-1363's hold applies only to the next new call the caller starts, never to a resend.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The program waits as long as the provider says (Priority: P1)

A person turns on header pacing for a long run. After each answer, the program reads how many requests and tokens remain and when the window resets. When the next call would go past what remains, it waits until the reset before sending. The wait is shown and logged with the header that caused it.

**Independent Test**: a scripted provider answers with headers saying 0 requests remain, resetting in 1.5 s, on a test clock. The next call waits 1500 ms and is then sent. The attempt log shows `pace_wait=1500 pace_source=requests`. A second case with 10 000 tokens remaining and a worst-case reservation of 12 000 waits until the tokens reset.

**Acceptance Scenarios**:

1. **Given** 0 requests remaining and a reset in 1.5 s, **When** the next call starts, **Then** it waits 1500 ms, and the wait and its source are logged.
2. **Given** enough requests and tokens remaining, **When** the next call starts, **Then** there is no wait and no pace entry.
3. **Given** a reset that would make the wait longer than the longest wait allowed or the run's remaining time, **When** the call starts, **Then** nothing is sent and the call ends with `budget.pace_header`, which names the wait.
4. **Given** the planted fault (a fixed 1 s sleep that ignores the headers), **When** the test runs, **Then** it fails, because the logged wait is not 1500 ms.

---

### User Story 2 - A 429 stops the run (Priority: P1)

With header pacing on, a 429 means the pacing guess was wrong. The run stops at once. The request is not sent again, the key is not switched, and the person is told the provider's wait and the next step ("try again after <time>").

**Independent Test**: a scripted 429 with `retry-after: 20` and the pacing option on. Exactly 1 send happens, 0 resends and 0 key switches. The failure has kind rate-limited and HTTP status 429, keeps the code the adapter already gives, and its message gives the 20 s wait.

**Acceptance Scenarios**:

1. **Given** pacing on and a 429, **When** it arrives, **Then** 1 send is made, 0 resends happen, and the key stays the same.
2. **Given** pacing off (the default), **When** a 429 arrives, **Then** the MG-176/177 behaviour is unchanged.

### Edge Cases

- If the headers are missing or cannot be read, nothing is learned. The local pace (if set) still applies, and the log says "no rate-limit headers".
- If the reset time is in the past, there is no wait.
- If both the request and token limits apply, the longer wait wins, and the source names both.
- A replayed call (journal) sends nothing and does not pace.
- When the local requests-per-minute pace is also on, both waits are worked out and the longer one is used; the source names which (for example "local" or "requests").
- Cancelling during a pace wait ends the call at once with the existing "cancelled; nothing was sent" result.
- If the headers come from a compatible server (`x-ratelimit-*`, durations like "1s" or "6m0s"), they are read the same way. An unknown form is ignored and logged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With header pacing on, each answer's rate-limit headers MUST update the remaining requests and tokens and their reset times.
- **FR-002**: Before each send, the call MUST wait until the reset when the remaining requests are 0, or when the remaining tokens are below the call's worst-case reservation. The wait is the time left until that reset, never a fixed value. The worst case is the same upper bound the budget check already uses before a send: the estimated input tokens plus the requested output limit.
- **FR-003**: Every pace wait MUST be logged on the attempt with its length and source (requests, tokens or both).
- **FR-004**: A needed wait longer than the longest allowed retry wait (the existing limit, default 60 s), or than the run's remaining time, MUST end the call before the send with `budget.pace_header`.
- **FR-005**: With header pacing on, a 429 MUST end the call after one send, with no resend and no key switch, whatever the rate-limit retry count says. The message states the provider's wait.
- **FR-006**: Header pacing MUST be off by default, and a stored limit set without the option reads as off. With it off, sends, retries, logs and stored runs are unchanged.
- **FR-007**: Tests use scripted providers and a test clock. They make no real send and spend 0 USD.

### Key Entities

- **Rate-limit state**: requests remaining, requests reset time, tokens remaining, tokens reset time, header family (claude or compatible).
- **Pace entry on an attempt**: wait in ms, source.

## Success Criteria *(mandatory)*

- **SC-001**: The logged wait equals the header's time to reset within 1 ms on the test clock, in 2 of 2 cases.
- **SC-002**: 0 resends and 0 key switches after a 429 with pacing on, 1 of 1.
- **SC-003**: The planted fixed sleep is caught, 1 of 1.

## Assumptions

- About 2 hours. No split, but build it in the same group as MG-1363 (shared send loop and log line).
- The option lives beside the existing pace limit (a budget limit the person sets). No GUI change in this feature; a settings toggle would be a GUI split.
- No metric rows are added.
