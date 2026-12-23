# Feature Specification: The Claude API verb route follows the limits (MG-4106)

**Feature Branch**: `fix/mg-4105-running-work-offline` (after MG-4105, which adds the retired route)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4071's search. The studio keeps one Claude API verb route session and reuses it while the network settings are equal.
A cost cap lowered in Provider Studio, a changed price, a changed output-token limit or another Claude model is not used by the
next verb: the preview shows the old price, and a send may pass the old cap.

## Clarifications

### Session 2026-12-22

- Q: Which stored values decide that the kept session is out of date? → A: Exactly the ones it is built from: the cost cap, every
  price (input, output, cache write, cache read, price model, currency), the output-token limit and the Claude model (FR-001).
- Q: What happens to a preview made before the change? → A: Its send is refused `route.api.retired` (MG-4105) and the person
  prepares again; the new preview shows the new price and cap (FR-003).
- Q: Does a change of song rebuild the session? → A: No; consent is per song inside one session, and the song is not one of
  the values the session is built from (Edge Cases).
- Q: What happens to a send still running on the old session when the next click builds a new one? → A: The retire cancels it;
  the request is held as uncertain and never resent (Edge Cases; this replaces "that send finishes on the old session").

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A lowered cap stops the next verb (Priority: P1)

The person used a verb on the Claude API, then lowers the cost cap in Provider Studio below the next request's cost. The next verb
is refused before anything is sent, naming the cap.

**Independent Test**: the decision whether the kept session is current, over stored values, plus the route's own cap refusal
(core.api_verb_route, budget over cap), with scripted mocks only.

**Acceptance Scenarios**:

1. **Given** a kept session built with a 5 USD cap, **When** the cap is lowered to 0.000001 USD, **Then** the kept session is
   no longer current, a new one is built with the new cap, and the next send is refused over the cap with 0 provider calls.
2. **Given** a kept session, **When** nothing it is built from changed (for example streaming was switched), **Then** it is
   reused (no new consent asked).

---

### User Story 2 - A changed price shows in the next preview (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a kept session, **When** the output price changes, **Then** the next preview is made by a new session with the new
   price.
2. **Given** a preview made before the change, **When** Send is pressed, **Then** it is refused `route.api.retired`.

### Edge Cases

- A change of song alone does not rebuild the session.
- A change made while a send runs: the send goes on until the next click needs a session; that click builds a new one and the
  retire cancels a send still running on the old one (held as uncertain, may be charged, never resent; MG-4105 FR-004).
- Network changes keep MG-4071's and MG-4105's behaviour.

## Requirements *(mandatory)*

- **FR-001**: The kept Claude API verb route session MUST be used only while its cost cap, prices, output-token limit and model
  equal the stored ones.
- **FR-002**: Otherwise the next click MUST build a new session from the stored values.
- **FR-003**: The replaced session MUST be retired (MG-4105): every later send through it is refused, nothing sent.
- **FR-004**: An unrelated change MUST NOT rebuild the session.
- **FR-005**: Checks use scripted mocks only, no real key (the window test plants an invented key built at run time in a memory store), no network; a planted fault (today's early return) is caught.

## Success Criteria *(mandatory)*

- **SC-001**: Each of the 4 value kinds (cap, a price, output limit, model) changed makes the kept session not current (4 of 4).
- **SC-002**: An unrelated change keeps it current (1 of 1).
- **SC-003**: After the cap is lowered below the request's cost, the next send reaches the provider 0 times.
- **SC-004**: The planted fault is caught.

## Assumptions

- The window-level send through a real connection is not exercised (no key may be used); the decision and the route's own cap
  refusal are tested separately. Built and tested in a later batch.
