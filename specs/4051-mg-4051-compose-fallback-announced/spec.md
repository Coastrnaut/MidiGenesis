# Feature Specification: When Claude or a local model fails during Compose, the studio says what failed and that the song was made offline

**Feature Branch**: `fix/recheck-studio-1`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4051 (dependency MG-2570; re-check MG-2570 G1). Compose with Claude and Compose with the local model fall back
to the offline planner when the model fails; the reason goes only into the song's hidden metadata. The person sees one
word ("plan: algorithmic"), no failure, and nothing about whether the request was sent again. The project's rule is that
the offline fallback is always announced.

## Clarifications

### Session 2026-12-22

- Q: What does "nothing was sent again" mean on the local route, where a reply that is not a plan is retried with a repair
  hint by design (MG-2570)? → A: Nothing was sent again after the failure that ended the plan; the notice also says how many
  requests were sent for the plan, so a deliberate repair retry is visible and never hidden.

### Session 2026-12-23

Independent reader's repair (reader acc0, 2026-12-23), recorded as the answer of this autonomous run.

- Q: How does "exactly one request per failed plan" fit the local route's repair retry? → A: exactly one request reaches
  the model for a plan that ends on a provider failure; a malformed-reply repair retry (MG-2570) is counted in the notice,
  not refused (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed Claude plan is announced (Priority: P1)

The person composes with Claude. The request fails (a timeout, a refusal, or a reply that is not a usable plan). The song
is made with the offline planner. A notice and the status bar say what failed, that the song was made offline, and that
nothing was sent again.

**Why this priority**: the rule is that the offline fallback is never silent; a possibly charged request must be named.

**Independent Test**: the studio window offscreen, Compose with Claude, a scripted MOCK behind the real provider chain
that fails; read the notices and the status bar; count the requests.

**Acceptance Scenarios**:

1. **Given** Claude is set up and its request fails as overloaded, **When** the person composes, **Then** the song is made,
   one notice names the failure (its code), says the song was made offline and that nothing was sent again, the status bar
   says the same in short, and exactly one request reached the model.
2. **Given** Claude answers with text that is not a plan, **When** the person composes, **Then** the notice names the
   rejected plan the same way.

### User Story 2 - A failed local-model plan is announced (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the local model is set up and its request fails, **When** the person composes with it, **Then** the same kind of
   notice and status text appear, and exactly one request reached the model.

### Edge Cases

- No provider configured: the song is made offline as asked; there is no failure to announce (no notice).
- A cancelled plan is not replaced and not announced as a fallback (it stays a cancel).
- A successful plan shows no fallback notice.
- Every place that writes the fallback reason is listed (AC-2): only these two Compose routes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a Compose plan request to Claude or to the local model fails and the song is made with the offline
  planner, the studio MUST post one visible notice that names the failure, says how many requests were sent for the plan,
  says the song was made offline and says that nothing was sent again after the failure.
- **FR-002**: The status bar after that Compose MUST say that the song was made offline because the AI plan failed (not only
  the word "algorithmic").
- **FR-003**: The fallback reason for a failed Claude plan MUST name the failure code and kind and that the request was not
  sent again.
- **FR-004**: No request MUST be sent again by itself: exactly one request reaches the model for a plan that ends on a
  provider failure; a malformed-reply repair retry (MG-2570) is counted in the notice, not refused.
- **FR-005**: Every place that writes the fallback reason MUST be listed with file and line and announced the same way.
- **FR-006**: The acceptance test MUST go the person's way (studio window offscreen, Compose on each route, MOCK behind the
  real provider chain), and a planted fault (only the status word, as before) MUST make it fail.

### Key Entities

- **Fallback notice**: one notice in the studio's notice center; names the failure, the offline making and "nothing was sent
  again".

## Success Criteria *(mandatory)*

- **SC-001**: On each of the two routes, a failed plan gives 1 notice with the failure code, "offline" and "nothing was sent
  again", and the status bar text names the offline making.
- **SC-002**: Exactly 1 request reaches the model for a failed plan on each route.
- **SC-003**: 0 fallback notices after a successful plan and with no provider configured.

## Assumptions

- The song's metadata keeps its fallback reason (readers and tests of it stay valid).
- The local route's existing retries after a malformed reply are part of its rule (MG-2570) and are not counted as a resend
  after a provider failure; the test uses a provider failure.
