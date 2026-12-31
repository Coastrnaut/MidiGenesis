# Feature Specification: Every planned musical unit counted once, and possibly processed requests held for the person (MG-2354)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2354-mg-2354-extends-mg-177-provider-resilience-privacy-provider-consent`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2354 (R8-081; unit R-IDEA-41653; full review R-IDEA-6259), a rule-8 addition to the passed MG-177 provider
resilience, started under owner decisions 311 and 323. AC-1: provider failure types alone do not enforce a
musical-outcome denominator (residual after MG-177). AC-2: MG-177 FR-006 still allows a resilient resend on overload,
5xx, timeout and network, contradicting the rate-limit-only rule; holding uncertain outcomes for the person's decision
is not specified. Tests `backlog.r8_081.ac01` and `backlog.r8_081.ac02`.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Is an overload (529) after sending held, given the durable policy pauses on it rather than asking? → A: Yes. A
  pause also waits for the person, and the owner rule counts 529 as possibly processed; in the tally it is "uncertain
  (held)".
- Q: Is a server error that the provider marked "do not retry", or a 5xx other than 500/502/503, held? → A: Yes, held
  in the in-memory pipeline (conservative: it was sent and may have been processed); the durable policy calls it
  permanent, which also never resends it.
- Q: How must the held rule agree with the durable policy? → A: Containment: every kind the durable policy asks the
  person about (ambiguous) or pauses on after sending is held; nothing held is a kind the durable policy repeats
  automatically (transient); refusals before sending are never held.
- Q: How does the tally know which units were planned? → A: The caller passes the list of planned unit names; the
  denominator is its length, and "not attempted" lists the names without an outcome.
- Q: Which unit outcome counts when a unit had several attempts? → A: The last attempt; earlier attempts stay in the
  audit and budget records. Since 2026-12-31 an earlier attempt that is held also stays in the held list (FR-003).

### Session 2026-12-31 (research's sentences)

- Q: Where is the tally shown? → A: Where songs are planned: the song-cost report of a factory run (MG-4019) gives the six groups
  over the planned songs. The one-request batch of the Provider studio gets no tally.
- Q: How is "answered without music" shown? → A: "No usable music: the provider refused, or its answer had none." The stored name
  stays `answered_no_music`.
- Q (agent's default, reversible): Is a canceled or expired batch item an exception to FR-007? → A: Yes, by its code only
  (`batch.canceled`, `batch.expired`): the provider says that it was not processed. The money booked for it is not touched here.
- Q (agent's default, reversible): Can the caller know better than the failure kind that a request may have been processed? → A:
  Yes. It then says so, and the unit is held whatever the kind is.

## Background

MG-177 gave every provider problem a typed failure kind with a remediation hint, bounded backoff and a visible
local-only fallback. Two gaps remain.

First, a failure kind describes one request. When the person asks for a set of musical units (the songs of a batch,
the sections of a full song, the takes of a run) and some requests fail, are refused, are cancelled or never start,
nothing makes sure each planned unit is counted exactly once in the result. A summary built from the successful
answers alone hides the units that produced no music, and a rate like "8 of 8 songs succeeded" can be computed over
the 8 that answered instead of the 12 that were asked for.

Second, MG-177's FR-006 says the resilient policy resends overload, server errors, timeouts and dropped connections.
The owner rule of 2026-12-03, which the code follows, is stricter: only a rate limit (refused before processing) or a
request that certainly never left this computer is repeated automatically; anything that may already have been
processed and charged is never resent by itself. The durable retry policy (MG-372) already turns such a failure into
"ask the person"; the in-memory pipeline returns it to the caller without saying it is held for a decision.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every planned unit appears once in the outcome (Priority: P1)

The person asks for 12 songs. 8 come back with music that was validated and kept, 1 answer had no usable music, 1
request timed out after it was sent, 1 was refused before sending by the budget, and 1 never started because the run
was stopped. The outcome summary shows 12 as the denominator and puts each song in exactly one group: music kept,
answered without music, uncertain (held), refused before sending, cancelled, or not attempted.

**Why this priority**: AC-1; without a fixed denominator, failure types cannot stop survivorship in reported results.

**Independent Test**: a planted run of 12 units with one unit in each non-success group; the tally has denominator 12,
group counts 8/1/1/1/0/1, and the kept rate is 8/12.

**Acceptance Scenarios**:

1. **Given** 12 planned units and outcomes for 11 of them, **When** the tally is built, **Then** the missing unit is
   counted "not attempted" and the denominator is 12.
2. **Given** an outcome for a unit that was not planned, or two outcomes for the same unit, **When** the tally is built,
   **Then** it is refused with `outcome.tally_invalid` naming the unit, and no partial summary is produced.
3. **Given** a successful provider answer whose music was not validated and stored, **When** it is classified, **Then**
   it is "answered without music", never "music kept".
4. **Given** mock or replay answers, **When** the tally is built, **Then** each unit is labelled mock and the summary
   never reports them as a real model's results.

---

### User Story 2 - Only requests that were certainly not processed are repeated by themselves (Priority: P1)

Requests that end with overload, a server error, a timeout or a dropped connection after sending are never resent
automatically, whatever retry policy a caller builds. Rate limits are repeated within MG-177's bounded backoff, and a
request that never left this computer may be repeated as the durable policy allows.

**Why this priority**: AC-2; a resend of a possibly processed request can charge twice.

**Independent Test**: a scripted provider fails once with each kind and then succeeds; for every kind except the rate
limit exactly one request is made, under the default, the rate-limit-only and a hand-built policy that lists the kind.

**Acceptance Scenarios**:

1. **Given** each of overload, server error, timeout, network after sending and uncertain delivery, **When** a request
   fails that way, **Then** exactly 1 request is made and the result is returned with the failure.
2. **Given** a rate limit followed by success, **When** the request is sent, **Then** at most the policy's bound plus
   one requests are made, as in MG-177.
3. **Given** a caller-built policy that lists a kind other than the rate limit, **When** it is validated, **Then** it is
   refused with `retry.invalid_policy` and the message says such failures are held instead.

---

### User Story 3 - A possibly processed request is held for the person's decision (Priority: P1)

When a request may have been processed (overload, server error, timeout or network after sending, uncertain
delivery, a cancellation after sending), the result says it is held: it was not repeated, it may have been charged, and
it will be sent again only if the person chooses to retry. In the outcome tally it is in the "uncertain (held)" group
with its unit name.

**Why this priority**: AC-2 second half; "not resent" without "held for you" leaves the person unaware a decision is
theirs.

**Independent Test**: the in-memory pipeline with a scripted server error returns a result marked held with the hold
text; the durable policy for the same failure asks the person or pauses; the containment rule holds for every kind.

**Acceptance Scenarios**:

1. **Given** the in-memory pipeline, **When** a request ends with a possibly processed failure, **Then** the result is
   marked held, its message says it may have been processed and is not repeated unless the person chooses to retry,
   and no further request is made.
2. **Given** the same failure kinds, **When** they are classified by the in-memory rule and by the durable retry policy,
   **Then** every kind the durable policy asks the person about or pauses on after sending is held, and no held kind is
   one the durable policy repeats automatically.
3. **Given** a refusal before sending (offline, policy, consent, credential, budget limit), **When** it is classified,
   **Then** it is not held: nothing was sent, nothing can have been charged.

### Edge Cases

- A rate limit that is still refused after the last allowed retry is "answered without music", not held (the provider
  refused it before processing).
- A spend-limit answer is not retried and not held (it was refused; the person must raise the limit).
- A cancellation before sending is "cancelled"; a cancellation after the request left is "uncertain (held)". The one exception is a
  batch item that the provider itself reports as canceled before it was processed (FR-006, FR-008).
- The last attempt was never sent, but an earlier one was a batch item that expired: the unit counts by its last attempt, and the
  earlier attempt is still named as sent and not processed.
- A unit with several attempts is counted once, by its last attempt; its earlier attempts that are held stay in the held list.
- Planned units of 0, or more than 10,000: refused with `outcome.tally_invalid`.
- The local-only fallback (MG-177 User Story 3) answering after a held primary: the unit is counted by the fallback's
  answer, and the summary still lists the primary attempt as held with its notice.
- Older callers that build no tally and older results without the held mark behave as in MG-177.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST classify each planned musical unit's final outcome into exactly one group: music kept,
  answered without music, uncertain (held), refused before sending, cancelled, not attempted.
- **FR-002**: "Music kept" MUST require a successful answer whose music was validated and stored; a successful answer
  alone is "answered without music".
- **FR-003**: An outcome tally MUST take the list of planned unit names as its denominator, count every planned unit once,
  count units without an outcome as "not attempted", and refuse unknown or duplicate units and denominators outside
  1..10,000 with `outcome.tally_invalid`. The group of a unit follows its last attempt, but every earlier attempt of the unit that is
  held stays in the held list with the unit name, failure kind and code, whatever the last attempt gave. The summary says: N songs
  planned, K kept, H earlier or last requests may have been charged.
- **FR-004**: Every rate or share reported from a tally MUST use the planned denominator; group counts and the
  denominator MUST always add up. When a tally holds a mock unit, the share is shown only with the number of mock units beside it (8
  of 12 kept, 3 of them mock), never alone.
- **FR-005**: This feature MUST state the resend rule that replaces MG-177 FR-006: only a rate limit, and a request that
  certainly never left this computer, may be repeated automatically; overload, server errors, timeouts, network
  failures after sending and uncertain delivery MUST never be resent by themselves under any policy.
- **FR-006**: A possibly processed failure (overload, server error, timeout or network after sending, uncertain
  delivery, a response cut off mid-stream, cancellation after sending) MUST be marked held in the in-memory pipeline's result, with a message that it
  may have been processed and is repeated only if the person chooses to retry. A batch item that the provider reports as canceled or
  expired before it was processed (batch.canceled, batch.expired) is not held: a canceled one counts as cancelled, an expired one stands in
  the group "refused before sending", and neither is listed as possibly charged; what a text says of it is FR-008. A batch item without any
  result (batch.missing) stays held.
- **FR-007**: The held rule MUST contain the durable retry policy's "ask the person" class and its pauses after
  sending, and MUST NOT hold any kind the durable policy repeats automatically. The rule is about failure kinds; the two batch codes of
  FR-006 are excepted by their code.
- **FR-008**: Refusals before sending MUST NOT be held and MUST NOT count as sent or charged. A canceled or expired batch item is no
  such refusal: it was sent. The tally lists every such attempt (unit name, kind, code), earlier ones too, and a text for the person
  names both facts: the provider says that it did not process the request, and its highest possible cost stays booked. It never reads
  "refused before sending" or "cancelled" alone. The tally changes no booked amount.
- **FR-009**: Tallies and held marks MUST contain only unit names, groups, failure kinds and codes; never prompts,
  answers, credentials or file paths.
- **FR-010**: Results without the held mark and callers without a tally MUST behave exactly as in MG-177, and its tests
  MUST pass unchanged.
- **FR-011**: Tests MUST use scripted and fault-injection providers and planted outcomes only; zero outbound
  connections; mock results are labelled mock.

### Key Entities

- **Planned unit**: one musical item the person asked for (song, section, take), named by the caller.
- **Unit outcome**: the unit name, its final provider result, whether the request left this computer, whether music was
  validated and stored, and whether the result was a mock.
- **Outcome tally**: denominator, the six group counts, the units in each group, the kept share.
- **Held mark**: on a result, "may have been processed; not repeated unless you choose to retry".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For planted runs of 1, 12 and 10,000 units, group counts add up to the denominator in 100% of runs, with 0
  units missing or counted twice.
- **SC-002**: For every possibly processed failure kind, exactly 1 request is made under all three policies tested.
- **SC-003**: On a table covering every failure kind, the containment rule of FR-007 holds in 100% of rows.
- **SC-004**: All existing MG-177, MG-176 and MG-372 tests pass unchanged.
- **SC-005**: With the MG-177 behaviour restored (a tally from successful answers only, no held mark), both
  `backlog.r8_081.ac01` and `backlog.r8_081.ac02` fail.

## Traceability

- AC-1 → User Story 1, FR-001..FR-004, SC-001. AC-2 → User Stories 2 and 3, FR-005..FR-008, SC-002, SC-003.
  Privacy → FR-009, FR-011. Old route → FR-010, SC-004. Planted revert → SC-005.

## Dependencies

- Extends MG-177 (pass); relies on MG-176 (budget loop), MG-341 (in-flight uncertainty) and MG-372 (durable retry
  policy). MG-177's spec folder is frozen; FR-005 here records the corrected rule and the lead notes the wording
  supersession in the ledger.

## Assumptions

- Callers that plan musical units (batch, full-song runner, factory runs) name their units; wiring each caller to build
  a tally and show it in the studio window or reports is follow-up work (the first is MG-4019, a factory run's song cost); this feature delivers the rule and the held
  mark. The one-request batch of the Provider studio gets no tally.
- "Validated and stored" is supplied by the caller (it knows whether its music passed validation and was saved).
