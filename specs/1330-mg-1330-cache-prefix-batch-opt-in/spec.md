# Feature Specification: Cached stable prompt prefix and an opt-in batch route that keeps consent and caps

**Feature Branch**: `feat/g-privacy`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1330 (CAP-0044, privacy and provider, provider keys and connection; nearest MG-255). This spec covers AC-1
only: "cache prompt prefix offer batch route: stable prefix cached, batch opt-in keeps consent and caps" (fail: batch
used without opt-in or skipping the cap check); test `backlog.cap_0044.ac01_cache_prompt_prefix_offer_batch_rout`.
AC-2 (uncached-equivalent booked counter), AC-3 (uncached-equivalent allowance as a design counter the route adds) and
AC-4 (the study logs cache-write tokens per request) are proposed as a split (cycle-time rule 7): each needs its own
counter design in the budget ledger and the studio window, more than the 3 h budget of this group slot.

**Process record (2026-12-20)**: the first version of spec.md, its clarifications, plan.md, the checklists and tasks.md
were written directly, not through the Spec Kit skills. The checklists were ticked in bulk, requirements.md from a copy of
another feature's, and analyze ran after the code was written. The checklists were reviewed item by item later the same
day. That review found that this spec leaves out what AC-1 asks for: nothing turns caching on and no batch route is
offered. The feature stays open until that is specified and built.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The stable part of a request is marked for caching (Priority: P1)

A caller that repeats the same system prompt and tool list across many requests (a factory batch, a study lane) asks
for the stable prefix to be cached. The Claude request then marks the system prompt and the last tool definition as a
cache breakpoint, so the provider can reuse them. A caller that does not ask sends exactly the bytes it sent before.

**Why this priority**: the prefix is the largest repeated part of each request; marking it is the cost lever, and it
must never change requests that did not ask.

**Independent Test**: build a request body with and without the cache option and compare.

**Acceptance Scenarios**:

1. **Given** a request with a system prompt and two tools and the cache option on, **When** the Claude body is built,
   **Then** the system prompt and the last tool (only) carry the provider's short-lived cache mark.
2. **Given** the same request with the option off, **When** the body is built, **Then** it is byte-identical to the body
   before this feature (system as a plain string, no cache marks).
3. **Given** the option on, **When** the request hash is computed, **Then** it differs from the option-off hash (the
   option is recorded), and option-off hashes are unchanged.
4. **Given** the option on and a local (OpenAI-compatible) route, **When** its body is built, **Then** nothing about
   caching is sent (the local route has no such field).

---

### User Story 2 - The batch route is used only with an opt-in, consent and a passed cap check (Priority: P1)

A caller asks to send a request on the batch route (slower, cheaper). The route is taken only when the person opted in
to batch for this work, cloud consent is recorded, and the cap check passes for the request's preflight estimate against
the remaining limits. Otherwise the request is refused before anything is sent, naming the missing condition; nothing
switches route silently.

**Independent Test**: decide the batch route on planted inputs for each missing condition and for all present.

**Acceptance Scenarios**:

1. **Given** no batch opt-in, **When** the batch route is asked for, **Then** it is refused `batch.not_opted_in`.
2. **Given** opt-in but no recorded consent, **Then** it is refused `batch.consent_missing`.
3. **Given** opt-in and consent, and the estimate would exceed a cap (requests, input tokens, output tokens, total
   tokens or cost), **Then** it is refused `batch.over_cap` naming the dimension.
4. **Given** opt-in and consent, and a cost cap but no known price for the model, **Then** it is refused
   `batch.cap_unchecked` (a cap that cannot be checked is not skipped).
5. **Given** all three present and within every cap, **Then** the batch route is allowed and the decision records that
   the cap check ran.

### Edge Cases

- Empty system prompt and no tools with the cache option on: nothing to mark; the body equals the option-off body.
- Unlimited limits (all 0) pass the cap check with the check still recorded as run.
- The batch decision never sends anything and never changes route on refusal (no silent fallback or switch).

## Clarifications

### Session 2026-12-20

- Q: Is the cache option opt-in per request or always on for the Claude route? → A: Opt-in per request, default off, so every existing request and fixture keeps its bytes and hashes.
- Q: Does this id send requests on a batch endpoint? → A: No. It adds the batch route decision (opt-in, consent, cap
  check) that any batch sender must pass; the batch sender itself is not in this id.
- Q: What does the cap check compare? → A: Spent totals plus the request's preflight estimate (1 request, estimated
  input, max output tokens, their sum, estimated cost) against each non-zero limit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A request MAY ask for its stable prefix to be cached (default off).
- **FR-002**: With the option on, the Claude body MUST mark the system prompt and the last tool definition with an
  ephemeral cache mark, and nothing else.
- **FR-003**: With the option off, the Claude body and the request hash MUST be unchanged.
- **FR-004**: With the option on, the request hash MUST record it.
- **FR-005**: The batch route MUST be allowed only when the person opted in, consent is recorded and the cap check
  passed; each missing condition MUST refuse with its own code.
- **FR-006**: A cost cap with no known price MUST refuse (`batch.cap_unchecked`), never pass unchecked.
- **FR-007**: The decision MUST send nothing and MUST NOT choose another route on refusal.

### Key Entities

- **Cache option**: a per-request flag.
- **Batch route decision**: inputs (opt-in, consent, limits, spent totals, preflight estimate); output allowed or a
  refusal code and message, plus whether the cap check ran.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `backlog.cap_0044.ac01_cache_prompt_prefix_offer_batch_rout` passes: 4 body scenarios and 5 route
  scenarios.
- **SC-002**: Existing Claude body, audit and budget tests stay green (bytes and hashes of option-off requests unchanged).

## Assumptions

- Planted requests and inputs only; no provider is contacted.
- AC-2..AC-4 are a proposed split.
