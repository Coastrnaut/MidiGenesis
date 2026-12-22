# Feature Specification: Timeout told apart from a connection failure (MG-2580)

**Feature Branch**: `feat/r7-g002-privacy`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-2580 (R8-307), extends the passed MG-590 connection status and fallback. Part 1: AC-1, AC-5, AC-6.

## Clarifications

### Session 2026-12-21

- Q: What short text names a remote timeout on the status line? → A: "no answer in time"; the announcement reads "<provider> did not answer in time".
- Q: Is AC-4 (Continue offline) already covered by a named test? → A: Partly: test_ai_song_flow and test_ai_connection_e2e press Continue offline; naming that control as the AC-4 proof is left to the split part, with this feature naming those tests.
- Q: Where is the AC-1 test? → A: A core check of the status machine and its texts (backlog.r8_307.ac01, what the studio screen shows), plus a studio-window test (test_connection_timeout_status) for the screen itself and the send count.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The studio says whether the provider was slow or unreachable (Priority: P1)

A person composing with Claude sees the studio fall back to offline. Today the status reads "not reachable" both when
the provider could not be reached and when it did not answer in time. The person cannot tell whether to check the
network or simply try again. The status and its announcement now say "no answer in time" for a timeout and keep
"not reachable" for a connection failure; both keep the offline fallback and the Retry button.

**Why this priority**: AC-1; the two failures need different actions from the person.

**Independent Test**: Feed a timeout and a connection failure to the studio's status for a remote provider and read
the status text and announcement of each.

**Acceptance Scenarios**:

1. **Given** a connected remote provider, **When** a request times out, **Then** the status reads "AI: error (no
   answer in time), working offline", the announcement says the provider did not answer in time, and Retry is offered.
2. **Given** a connected remote provider, **When** a request cannot reach it, **Then** the status reads "AI: error (not
   reachable), working offline" as before, and Retry is offered.
3. **Given** the planted MG-590 mapping (timeout shown as not reachable), **When** the same timeout is checked,
   **Then** the test refuses it.

---

### User Story 2 - Retry checks, never resends (Priority: P2)

The person presses Retry. The studio runs one connection check of the same provider; the request that failed is not
sent again, and the count of requests the provider received does not change.

**Why this priority**: AC-5 and AC-6; Retry must be proved by a send count, not by the absence of a flag.

**Independent Test**: In a real studio window with a scripted provider, count the provider's sends before and after
Retry.

**Acceptance Scenarios**:

1. **Given** a timeout from the scripted provider in the studio window, **When** the person presses Retry, **Then** one
   check of the same provider runs, no other provider is checked, and the provider's send count is unchanged.

### Edge Cases

- The local model keeps its own names (MG-2299): "local model slow" for a timeout, "local model unavailable" for a
  connection failure.
- A timeout while connecting (no answer to the first check) is the same timeout state.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A remote provider's timeout MUST give its own cause, shown as "no answer in time", distinct from "not
  reachable".
- **FR-002**: The announcement for a timeout MUST say the provider did not answer in time and that the studio continues
  offline.
- **FR-003**: Both failures MUST keep the offline fallback and offer Retry.
- **FR-004**: Retry MUST run one check of the same provider and MUST NOT send the failed request again (send count
  unchanged).
- **FR-005**: Local provider names (MG-2299) and every other cause MUST stay unchanged.
- **FR-006**: Mock providers only, no network.

## Success Criteria *(mandatory)*

- **SC-001**: 1 timeout and 1 connection failure give 2 different status texts and 2 different announcements.
- **SC-002**: The planted MG-590 mapping fails the test (1 of 1).
- **SC-003**: After Retry the scripted provider's send count is unchanged and exactly 1 check of the same provider ran.
- **SC-004**: Only the expectations that named a remote timeout "not reachable" change (named in the hand-back).

## Assumptions

- AC-2 (a task kept recoverable naming its original destination), AC-3 (offline label and recorded provenance agree)
  and AC-4 (a named, tested Continue offline control) are later parts of a split unless an existing named test covers
  them.
