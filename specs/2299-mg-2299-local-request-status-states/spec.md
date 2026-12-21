# Feature Specification: Local request status names unavailable, slow and cancelled

**Feature Branch**: `feat/g-privacy`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2299, a rule-8 addition to the passed MG-062 (Local LLM connection); source R8-026 (CX015-0273). Ledger
AC-1: a musician-visible status at the provider-status UI action names three separate states of a local model request:
unavailable, slow and cancelled (residual after MG-062). Test `backlog.r8_026.ac01` fails when the MG-062 behaviour is
restored (today a local server that is not running and a local server that is too slow both read "not reachable", and a
request the person cancelled leaves no status at all).

## Clarifications

### Session 2026-12-20

- Q: Should a cancelled request also be marked for remote providers (Claude, compatible HTTPS)? → A: No; only local requests gain the cancelled mark, so the passed MG-590 remote behaviour stays byte-identical (FR-003, FR-005).
- Q: Should the slow status show the time limit in seconds? → A: No; the status and announcement use the plain words "did not answer in time" without a number, since the limit is the one MG-062 already applies and may differ by setting (FR-002).
- Q: Does "local provider" include a compatible HTTPS endpoint on another computer? → A: No; only the loopback local-model provider kind; remote compatible endpoints keep the remote wording (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The musician can tell why the local model did not answer (Priority: P1)

A musician uses a local model (LM Studio on this computer). A request does not produce an answer. The AI status in the
studio says which of three things happened, in plain words:

- **unavailable**: the local model server is not running or refused the connection;
- **slow**: the server was reached but gave no answer within the time limit, so the request was stopped;
- **cancelled**: the musician cancelled the request.

Each wording also says the studio keeps working offline (for unavailable and slow) or that nothing else happened (for
cancelled), and that nothing was resent and no other provider was used.

**Why this priority**: it is the whole ask; "not reachable" for a slow server sends the musician to start a server that
is already running, and a silent cancel looks like a hang.

**Independent Test**: drive the studio's AI status with a local provider through the three failures (planted failures,
no server) and read the status text and the announcement for each; the three texts differ and each names its state.

**Acceptance Scenarios**:

1. **Given** a local model is chosen, **When** a request fails because nothing answers on the server address, **Then**
   the status reads "AI: error (local model unavailable), working offline" and the announcement says the local model
   server is not running or refused the connection.
2. **Given** a local model is chosen, **When** a request is stopped at the time limit, **Then** the status reads
   "AI: error (local model slow), working offline" and the announcement says the server did not answer in time.
3. **Given** a local model is connected, **When** the musician cancels a request, **Then** the status reads
   "AI: connected, <label>, <model> (last request cancelled)", a polite announcement says the request was cancelled and
   nothing was resent, and the connection is not moved to offline.
4. **Given** any of the three, **When** the musician reads the status, **Then** the state is in the text (never colour
   alone) and Retry checks the same provider only (unavailable and slow); no request is resent.

---

### User Story 2 - Other providers keep their status (Priority: P2)

Claude and the other remote routes keep the wording and states they have today; only local requests gain the three
names.

**Why this priority**: the passed MG-590 status for remote providers must not change.

**Independent Test**: the same failures on a Claude provider give today's texts ("not reachable" for network and
timeout; cancel leaves the connection as it is with no announcement).

**Acceptance Scenarios**:

1. **Given** a Claude provider, **When** a network or timeout failure arrives, **Then** the status reads
   "AI: error (not reachable), working offline" exactly as before.
2. **Given** a Claude provider, **When** a request is cancelled, **Then** the status does not change.

### Edge Cases

- A new successful answer after a cancel clears "(last request cancelled)".
- A cancel while the local status is already error or offline: the status is unchanged (nothing was connected to cancel
  on), and no announcement is added.
- Two cancels in a row: one announcement for the first, none for the second identical one (no repeated noise).
- The same local failure twice in a row: the status does not change and no second announcement is made.
- A later different failure (for example slow after unavailable) replaces the cause and is announced.
- The musician chose offline: local failures and cancels do not change the offline status.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For a local provider, a network failure (no answer on the address, connection refused) MUST give the
  error state with cause `local_unavailable`, status text "AI: error (local model unavailable), working offline".
- **FR-002**: For a local provider, a timeout failure MUST give the error state with cause `local_slow`, status text
  "AI: error (local model slow), working offline".
- **FR-003**: For a local provider, a cancelled request MUST keep the connection state and mark the last request
  `cancelled`; the status text gains " (last request cancelled)" (after the model id, or after the label when no model
  id is known) and one polite announcement is made. Retry is not offered for the mark (the connection is fine). A later
  success, connect, failure, budget stop, offline choice or retry clears the mark.
- **FR-004**: The announcements of FR-001 and FR-002 MUST be assertive and the one of FR-003 polite. They MUST each name their state word (unavailable, slow, cancelled), say that
  nothing was resent and no other provider was used, and contain no prompt, key or message text from the failure.
- **FR-005**: Remote providers (Claude, compatible HTTPS) MUST keep their current mapping and texts.
- **FR-006**: Retry, offline fallback and consent rules MUST stay as they are: Retry checks the same provider only,
  nothing is resent automatically, there is no silent switch.
- **FR-007**: The rule MUST live in the Qt-free core status machine; the studio's status indicator shows it unchanged.
- **FR-008**: The state names MUST be available as stable ids (`local_unavailable`, `local_slow`, `cancelled`) so the
  test `backlog.r8_026.ac01` can assert them.

### Key Entities

- **Connection cause**: gains `local_unavailable` and `local_slow`.
- **Last request mark**: none or `cancelled`; shown in the status text while connected.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a local provider, the three failures give three different status texts, each containing its state
  word; 3 of 3 checked in the core test and in the studio status indicator test.
- **SC-002**: With the MG-062/MG-590 mapping restored (local network and timeout both "not reachable", cancel ignored),
  the test `backlog.r8_026.ac01` fails.
- **SC-003**: Remote-provider texts are byte-identical to before (existing connection status tests pass unchanged).
- **SC-004**: 0 resends and 0 provider switches in every transition (the machine's invariants).

## Assumptions

- "Local provider" means the provider kind for a loopback OpenAI-compatible server (LM Studio).
- The time limit is the one MG-062 already applies; this feature does not change it.
- Tests use planted failures only; no server, socket or real model is contacted.
- Out of scope: new retry behaviour, timeouts, or text for remote providers.
