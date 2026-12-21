# Feature Specification: Prompt caching setting, opt-in batch route and uncached-equivalent counters

**Feature Branch**: `feat/g-privacy`

**Created**: 2026-12-20

**Status**: Draft (rewritten 2026-12-20 to cover all four acceptance criteria)

**Input**: MG-1330 (CAP-0044, privacy and provider, provider keys and connection; nearest MG-255).

- AC-1 "cache prompt prefix offer batch route": stable prefix cached, batch opt-in keeps consent and caps; test
  `backlog.cap_0044.ac01_cache_prompt_prefix_offer_batch_rout` (fail: batch used without opt-in or skipping the cap
  check).
- AC-2 "an uncached-equivalent booked counter"; test `backlog.cap_0044.ac02_an_uncached_equivalent_booked_counte` (fail:
  a studio window where the counter is skipped).
- AC-3 "uncached-equivalent allowance is a design counter the route must add"; test
  `backlog.cap_0044.ac03_uncached_equivalent_allowance_is_a_d` (fail: a studio window where it is skipped).
- AC-4 "study logs cache-write tokens per request"; test `backlog.cap_0044.ac04_study_logs_cache_write_tokens_per_re`
  (fail: research records where it is skipped).

**Process record (2026-12-20)**: the first version of spec.md, its clarifications, plan.md, the checklists and tasks.md
were written directly, not through the Spec Kit skills. The checklists were ticked in bulk, requirements.md from a copy of
another feature's, and analyze ran after the code was written. The checklists were reviewed item by item later the same
day. That review found that the spec left out what AC-1 asks for: nothing turned caching on and no batch route was
offered. This version was then written through the skills, one step at a time. The request mark (FR-002 to FR-004) and the
batch decision (FR-007, FR-008) already existed in code at that point; the rest did not.

## Clarifications

### Session 2026-12-20

Answered with documented defaults, without asking (autonomous run).

- Q: Does the cost check of a batch count on the provider's batch discount? → A: No. It uses the full prices, so a wrong discount can never pass a limit (FR-007).
- Q: What does a batch cost in the books when its submission has an unknown outcome? → A: The worst case of every request, because the provider may have accepted it (FR-015).
- Q: When is an offer accepted? → A: Only by an explicit yes of the person to that offer. The opt-in setting alone never accepts one (FR-010).
- Q: Does the uncached-equivalent allowance also stop normal requests? → A: No. Normal requests keep the cost limit as it is; the allowance binds the batch route, and the window shows the counter for both (FR-019).
- Q: Can an accepted offer be used a second time? → A: No. One accepted offer gives at most one submission, also after a refusal by the provider; a new try needs a new offer (FR-012).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person can turn prompt caching on (Priority: P1)

A person who sends many Claude requests with the same instructions turns on "Cache the repeated part of Claude requests"
in the Models panel. From then on each Claude request marks its instructions and tool list so the provider can reuse them.
The setting is off until the person turns it on, and with it off every request is exactly what it was before.

**Why this priority**: the repeated part is the largest part of each request, and it is where the saving is.

**Independent Test**: save the setting, build a request through the normal route with a mock provider, and compare what is
sent with the setting on and off.

**Acceptance Scenarios**:

1. **Given** a new installation, **When** the settings are read, **Then** caching is off.
2. **Given** the person turned caching on, **When** the studio restarts, **Then** the setting is still on.
3. **Given** caching on and a request with instructions and two tools, **When** it is sent to Claude, **Then** the
   instructions and the last tool (only) carry the provider's short-lived cache mark.
4. **Given** caching off, **When** the same request is sent, **Then** its bytes and its recorded fingerprint are the same as
   before this feature.
5. **Given** caching on, **When** the request is recorded and previewed, **Then** the recorded fingerprint differs from the
   caching-off one, and the preview shows exactly the bytes that are sent.
6. **Given** caching on and a local model, **When** a request is sent to it, **Then** nothing about caching is sent.
7. **Given** caching on, a cost limit and prices, **When** the worst-case cost is checked before a send, **Then** it uses
   the dearer of the input and cache-write price; without a cache-write or a cache-read price the cost counts as unknown.
8. **Given** the provider window, **When** the person enters the two cache prices, **Then** they are kept with the other
   prices and used in the check and in the booked cost; left blank they are unknown, never 0.

---

### User Story 2 - A batch is offered and sent only with opt-in, consent and a passed cap check (Priority: P1)

Work that has several independent requests and no hurry can go as one batch, which is cheaper and slower. The person must
have opted in to batch. The offer states how many requests there are, what they can cost at most, what that would be
without caching or discount, how much of the allowance is left, and that results may take up to 24 hours. Only that exact
offer, accepted by the person, can be sent, once.

**Independent Test**: make offers and send batches through a mock route and a replay route; count what each route received.

**Acceptance Scenarios**:

1. **Given** no batch opt-in, **When** an offer is asked for, **Then** it is refused `batch.not_opted_in`.
2. **Given** opt-in but no recorded consent, **Then** it is refused `batch.consent_missing`.
3. **Given** opt-in and consent, and all requests together would pass a limit (requests, input tokens, output tokens, total
   tokens or cost), **Then** it is refused `batch.over_cap` naming the limit.
4. **Given** a cost limit and a cost that cannot be known, **Then** it is refused `batch.cap_unchecked`.
5. **Given** an accepted offer, **When** the batch is sent, **Then** the route receives one submission with every request
   under its own name, after personal data was removed, and only after the batch record was saved.
6. **Given** a batch whose requests differ from the accepted offer, or an offer nobody accepted, **When** it is sent,
   **Then** it is refused (`batch.offer_changed`, `batch.not_accepted`) and the route receives nothing.
7. **Given** consent withdrawn or a limit reached between the offer and the send, **When** it is sent, **Then** it is
   refused and the route receives nothing.
8. **Given** the record cannot be saved, **When** the batch is sent, **Then** it is refused (`batch.not_saved`) and the
   route receives nothing.
9. **Given** a submission whose outcome is not known, **When** the sender is asked again, **Then** it does not submit
   again and reports `batch.uncertain`.
10. **Given** results in any order, with one request failed and one missing, **When** they are collected, **Then** each
    result belongs to the request of its name, and the failed and the missing request are reported as such.
11. **Given** a result with a name that was not sent, or the same name twice, **Then** the results are refused
    (`batch.results_mismatch`) and nothing from them is used.
12. **Given** the provider window, **When** the person looks at the batch part, **Then** there is an opt-in control, off by
    default and kept across restarts, and a text that batch sending is not available in this version yet.
13. **Given** the opt-in, **When** the person asks for the batch offer in the window, **Then** the window names the first
    condition that is not met, or states the amounts of the offer, says again that sending is not available, and sends
    nothing. No question for consent is asked by it.

---

### User Story 3 - The person sees what the requests would have cost uncached (Priority: P2)

The provider window shows, beside the cost, the cost of the same requests with every input token at the normal input price.
The person can compare work with and without caching. The same number is counted against an allowance, so a discount never
makes room for more requests than the person allowed.

**Independent Test**: send a mock request that reports cache tokens and read the window; offer batches against a small
allowance.

**Acceptance Scenarios**:

1. **Given** a request that reported 100 input, 1000 cache-write, 2000 cache-read and 50 output tokens, and prices of 3
   and 15 per million, **When** the window is read, **Then** the uncached-equivalent counter shows 0.010050.
2. **Given** a request without reported usage, **When** it is booked, **Then** the counter uses the same worst case the
   budget charged.
3. **Given** a request whose model has no price, **Then** the counter shows how many requests it could not count, never 0
   for them.
4. **Given** a session cost limit, **When** the window is read, **Then** it shows the counter and the allowance (the same
   limit) together.
5. **Given** an allowance of which the counter has used so much that a batch no longer fits, **When** an offer is asked
   for, **Then** it is refused `batch.over_uncached_allowance`, even when cache reads kept the cost
   itself low enough to fit.
6. **Given** an offer that fits, **When** it is made, **Then** it states the amount it adds to the counter.

---

### User Story 4 - A study keeps the cache-write tokens of every request (Priority: P2)

A researcher reads the usage file of a study run. Every request with reported usage has its cache-write tokens, split into
the short and the long cache lifetime. A usage file where a request lost them is reported as a defect with its line.

**Independent Test**: check planted usage files.

**Acceptance Scenarios**:

1. **Given** a request that reported 30 cache-write tokens, 10 of them long-lived, **When** its row is written, **Then** it
   holds 20 and 10.
2. **Given** a file whose header lacks the cache-write columns, or a row with usage but no cache-write number, **When** it
   is checked, **Then** the defect and its line are named.
3. **Given** a request without reported usage, **When** its row is checked, **Then** it is accepted as not reported.

### Edge Cases

- Caching on with no instructions and no tools: nothing to mark; the request is the same as with caching off.
- Limits of 0 mean "no limit": the check still runs and passes.
- A batch of no requests, of more than 100, with a repeated or empty name, or for a mix of models is refused
  `batch.invalid` before anything else.
- A session without a cost limit has no allowance: the counter is shown alone.
- A cancelled batch: collecting stops, nothing is resent, and requests without a result are booked at their worst case.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to turn prompt caching for Claude on and off; it is off by default and kept across
  restarts.
- **FR-002**: With caching on, a Claude request MUST mark its instructions and its last tool with the provider's short-lived
  cache mark, and nothing else.
- **FR-003**: With caching off, a request's bytes and recorded fingerprint MUST be unchanged from before this feature.
- **FR-004**: With caching on, the recorded fingerprint MUST differ and the payload preview MUST equal the sent bytes.
- **FR-005**: With caching on, the worst-case cost before a send MUST use the dearer of the input and cache-write price,
  and MUST be unknown when the cache-write or cache-read price is missing. The person MUST be able to enter both prices.
- **FR-006**: The batch opt-in MUST be a separate setting, off by default. Turning caching on never turns it on.
- **FR-007**: A batch offer MUST be made only with opt-in, consent recorded for the batch's destination and model, and a passed check of every limit for all its
  requests together, at full prices without a batch discount; each missing condition refuses with its own code.
- **FR-008**: A cost limit that cannot be checked MUST refuse, never pass: when the batch's own cost is unknown, or when an
  earlier request of the session has an unknown cost.
- **FR-009**: An offer MUST state the number of requests, the worst-case cost, the uncached-equivalent amount it adds, the
  allowance left, and that results may take up to 24 hours.
- **FR-010**: Only an offer the person explicitly accepted MUST be sendable, with exactly its requests; the conditions of FR-007 are checked
  again immediately before the submission.
- **FR-011**: The batch record MUST be saved before the submission; if saving fails nothing is sent.
- **FR-012**: An accepted offer MUST lead to at most one submission. An unknown outcome is reported and never resent.
- **FR-013**: Every request of a batch MUST pass the same personal-data filter as a normal request before submission.
- **FR-014**: Results MUST be matched by name; unknown or repeated names refuse the whole result set. A
  reply passes the same untrusted-reply check as a normal one before it is used.
- **FR-015**: Each request of a batch MUST be booked: reported usage as reported, no reported usage, or an unknown submission outcome, at the worst case. A batch the provider refused is booked at 0.
- **FR-022**: The provider window MUST offer the batch route: the opt-in control, the check of its conditions with the
  amounts of the offer, and a plain statement that sending is not available while no live route exists. It sends nothing.
- **FR-021**: A submitted batch whose requests are not booked yet MUST count at its worst case in every later limit and
  allowance check.
- **FR-016**: No refusal in this feature chooses another route or provider.
- **FR-017**: The provider window MUST show the uncached-equivalent counter of the session and the number of requests it
  could not count. It covers the same requests as the session cost shown beside it.
- **FR-018**: The uncached-equivalent cost of a request is all its input tokens (new, cache-write and cache-read) at the
  input price plus its output tokens at the output price.
- **FR-019**: The session cost limit is also the uncached-equivalent allowance: the batch route MUST add each batch to the
  counter and MUST refuse one that passes the allowance. Normal requests add to the counter and are not refused by it.
- **FR-020**: Study usage rows MUST carry the cache-write tokens of each request with reported usage, and a check MUST name
  every row or header without them.

### Key Entities

- **Caching setting, batch opt-in**: two yes/no settings of the Claude connection, both off by default.
- **Batch offer**: the requests' fingerprints, the amounts of FR-009, and whether the person accepted it.
- **Batch record**: what was submitted (names and fingerprints, never the text), its state and the provider's batch name.
- **Uncached-equivalent counter**: amount, currency, number of requests not counted.
- **Study usage row**: one request with its token counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `backlog.cap_0044.ac01_cache_prompt_prefix_offer_batch_rout` passes: scenarios 1 to 11 of US2; it fails when
  the opt-in or the cap check is skipped. The companion test `backlog.cap_0044.ac01_cache_setting` passes: the 8
  scenarios of US1, and `backlog.cap_0044.ac01_batch_offer_control` passes: scenarios 12 and 13 of US2.
- **SC-002**: `backlog.cap_0044.ac02_an_uncached_equivalent_booked_counte` passes: US3 scenarios 1 to 3, and it fails when
  the window skips the counter.
- **SC-003**: `backlog.cap_0044.ac03_uncached_equivalent_allowance_is_a_d` passes: US3 scenarios 4 to 6, and it fails when
  the route does not add to the counter.
- **SC-004**: `backlog.cap_0044.ac04_study_logs_cache_write_tokens_per_re` passes: the 3 scenarios of US4.
- **SC-005**: Existing request, audit, budget and provider window tests pass unchanged.

## Assumptions

- No provider is contacted: tests use planted inputs, mock routes and replay routes.
- The batch sender works against a route it is given. The live route to the provider and continuing a batch after a restart
  are not in this feature (split agreed by the lead, 2026-12-20), so no batch can leave the program yet. The studio
  control stays in this feature and says so. The offer it shows is made for the window's own status-check request.
- How long the provider keeps batch data is not stated in the offer yet; the live route must state it before it can be
  used, as part of the proposed split.
- The short cache lifetime (5 minutes) is used; the long one is only counted when the provider reports it.
