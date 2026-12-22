# Feature Specification: Explain each provider failure against a saved status feed (MG-1323)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1323-mg-1323-privacy-provider-experiment-runner-mg-evidence-operator-inte`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1323 (CAP-0037; unit R-IDEA-10312; operator interact on the experiment runner, class
privacy-provider-consent-spend; nearest MG-341, MG-657, MG-1155, MG-1133, MG-101), started under owner decisions 311
and 323. Acceptance: "Supply timestamped mocked status feed and independent failure sequence; exercise confirmed
incident, ambiguous feed and unrelated failures. Plant outage inferred from one 429." Tests `backlog.cap_0037.acNN`.
Depends on MG-1351 (the shared outage rule and the saved status feed shape), specified in parallel.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Is the view a new command or an option of MG-1351's outage command? → A: A separate command, `outage-explain`,
  taking the same inputs (`--wire` repeated in run order, `--status-feed`, `--mock`); MG-1351's command and output stay
  unchanged.
- Q: When is a feed "older than the failure"? → A: When its saved time is strictly earlier than the failure's time; a
  feed saved at the same second covers it.
- Q: How does the view end and what are its exit codes? → A: It prints the rows and the verdict and exits 0 whether or
  not there is an outage; 2 wrong usage, 3 unreadable file, 7 the shared rule's refusals (damaged line, two providers,
  malformed or other-provider feed, refused path), 5 a disagreement between rows and verdict.
- Q: What does the view print? → A: One text line per failure (position, time, kind, sent, attribution, reason,
  incident id, counted) and the verdict line; with `--json` one document `mg.evidence.outage_explain/1` holding the rows,
  a summary (answered, failed, counted) and the shared verdict object unchanged.
- Q: Does the view list incidents that cover no failure? → A: Yes, under `incidents` with the ids of the failures each
  covers (an empty list when none), so a confirmed incident beside a single 429 is visible but explains nothing.

## Who runs what

- **Operator only, never an agent**: running paid lanes, saving a real provider status feed into a file, and every
  decision taken from the view (pause a lane, wait, resume). No agent or test fetches a status page or runs a lane.
- **Agent-doable (this feature)**: a read-only view in the evidence tool and tests on planted wire logs and planted
  (mocked) feeds.

## Background

When a paid lane stops on failures, the operator has to decide whether the provider is down (wait), whether the lane
itself is at fault (fix it), or whether the failures are noise. MG-1351 gives one answer for the whole lane: outage or
no outage, from a saved status feed or three consecutive provider-side failures. The operator also needs to see why:
for each failure, whether a confirmed incident in the feed covers it, whether the feed cannot settle it (an incident
that was never confirmed, or a feed saved before the failure happened), or whether it is unrelated to provider health
(a rate limit, a client error, a refusal). Without that view a single 429 next to an incident notice can look like an
outage, and an operator may pause, switch or resend on a wrong reading.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See each failure attributed (Priority: P1)

The operator gives the view the lane's failure sequence (its wire logs in run order) and a saved status feed with
timestamps. The view lists every failed request with its time and kind and one attribution: incident (a confirmed
incident covers it), ambiguous (the feed cannot settle it) or unrelated (its kind says nothing about provider health,
or no incident covers it while the feed was saved after it). It ends with the lane's outage verdict, taken from the
shared outage rule.

**Why this priority**: the acceptance's three cases (confirmed incident, ambiguous feed, unrelated failures).

**Independent Test**: `backlog.cap_0037.ac01` on planted wire logs and planted feeds.

**Acceptance Scenarios**:

1. **Given** two overloaded failures inside a confirmed incident's span and a feed saved after them, **When** the view
   runs, **Then** both are attributed incident with the incident id, and the verdict is outage, reason status incident.
2. **Given** a server-error failure inside the span of an incident that is not confirmed, **When** the view runs,
   **Then** it is attributed ambiguous (unconfirmed incident) and the verdict is no outage with the incident as a note.
3. **Given** a timeout failure at a time after the feed was saved and no open confirmed incident, **When** the view runs, **Then** it is attributed
   ambiguous (feed older than the failure).
4. **Given** a rate-limit failure, a client error and a content refusal, **When** the view runs, **Then** each is
   attributed unrelated with its kind as the reason.
5. **Given** a provider-side failure that no incident covers and a feed saved after it, **When** the view runs,
   **Then** it is attributed unrelated (no incident) and still counts toward the consecutive-failure rule.

---

### User Story 2 - One 429 never reads as an outage (Priority: P1)

A planted lane has one rate-limit failure (HTTP 429), once alone and once at a time covered by a confirmed incident.
The view attributes the 429 as unrelated (rate limit) in both, and the verdict is no outage in both.

**Why this priority**: "Plant outage inferred from one 429".

**Independent Test**: `backlog.cap_0037.ac02` on the two planted lanes.

**Acceptance Scenarios**:

1. **Given** one 429 and no other failure, no feed, **When** the view runs, **Then** no outage, consecutive 0, the 429
   unrelated.
2. **Given** one 429 inside a confirmed incident's span, **When** the view runs, **Then** no outage, the 429 unrelated
   (rate limit), the incident listed as covering no counted failure.

---

### User Story 3 - The view and the verdict never disagree (Priority: P2)

The view's attributions are consistent with the verdict: an outage for a status incident always names an incident
that covers a counted failure in the view; an outage for consecutive failures always shows three provider-side
failures in a row; a no-outage verdict never sits beside a counted failure attributed incident at the latest position.

**Why this priority**: an operator reads both; a disagreement would mislead.

**Independent Test**: `backlog.cap_0037.ac01` cases re-checked for agreement.

**Acceptance Scenarios**:

1. **Given** any planted lane of US1 and US2, **When** the view runs, **Then** the verdict equals the shared rule's
   answer for the same inputs and the agreement rules above hold.

### Edge Cases

- A feed saved at the same second as a failure covers it; saved strictly earlier: the failure is ambiguous (feed older).
- A confirmed incident without an end covers failures after the feed's saved time (the feed said it was ongoing), so
  such a failure is `incident`, not `feed_older`.
- No feed given: every provider-side failure is attributed ambiguous (no feed); unrelated kinds stay unrelated.
- A request failed before sending: listed as not sent, attributed unrelated (nothing reached the provider), never
  counted.
- Answered requests are not listed as failures but are counted in the summary (they reset the streak).
- Incident bounds are inclusive; an incident without an end is open.
- A feed of another provider, a malformed feed, a damaged wire line or two providers in the wire logs: refused exactly
  as the shared rule refuses them, with nothing shown as attributed.
- A failure covered by both a confirmed and an unconfirmed incident: incident (the confirmed one wins).
- Mock wire logs: the view is labelled mock when declared, as the shared rule does; a mock lane is never a real lane.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The view MUST read the lane's wire logs in the given order and an optional saved status feed, through
  the same readers and the same refusals as the shared outage rule (MG-1351).
- **FR-002**: The view MUST list every failed request with its time, kind, whether it reached the provider, and exactly
  one attribution: `incident` (with the incident id), `ambiguous` (reason: unconfirmed incident, feed older than the
  failure, or no feed) or `unrelated` (reason: its kind, not sent, or no incident).
- **FR-003**: A failure MUST be attributed `incident` only when its kind is provider-side (overloaded, server error,
  timeout, network), it reached the provider, and a confirmed incident's span covers its time.
- **FR-004**: A rate-limit failure (HTTP 429), a client error, a content refusal and any failure before sending MUST be
  attributed `unrelated`, whatever the feed says.
- **FR-005**: The view MUST end with the lane's verdict computed by the shared outage rule on the same inputs; it MUST
  NOT compute an outage by any rule of its own.
- **FR-006**: The view MUST report a disagreement as an error (exit 5) if an attribution contradicts the verdict as
  described in User Story 3; with correct inputs and rule this never happens.
- **FR-008**: The view MUST be a separate command taking the same inputs as the shared rule's command, MUST exit 0
  whether or not there is an outage, 2 on wrong usage, 3 on an unreadable file, 7 on the shared rule's refusals and 5 on
  a disagreement, and MUST list every feed incident with the failures it covers (possibly none).
- **FR-009**: Each failure MUST get its attribution by the first rule that matches, in this order: failed before
  sending (`unrelated`, `not_sent`); kind not provider-side (`unrelated`, `kind:<kind>`); covered by a confirmed
  incident (`incident`, its id); covered by an unconfirmed incident (`ambiguous`, `unconfirmed:<id>`); no feed
  (`ambiguous`, `no_feed`); feed saved strictly before the failure (`ambiguous`, `feed_older`); otherwise
  (`unrelated`, `no_incident`). A row is `counted` exactly when its kind is provider-side and it reached the provider,
  the same set the shared rule counts.
- **FR-007**: The view MUST be read-only: it never pauses, switches keys, resends, fetches a page, starts a program or
  reads credentials; tests use planted wire logs and feeds only (zero outbound connections).

### Key Entities

- **Failure sequence**: the sent requests of a lane in run order (from its wire logs): time, kind, reached the provider,
  answered or failed.
- **Saved status feed**: the shared rule's file: provider, saved time, incidents with id, confirmed flag, start and end.
- **Attribution row**: position, time, kind, sent flag, attribution, reason, incident id, counted toward the streak.
- **Verdict**: the shared rule's answer (outage or not, reason, consecutive count, incident, notes).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted lanes, 100% of failures get the expected attribution (confirmed incident, unconfirmed,
  feed older, no feed, rate limit, client error, refusal, not sent, no incident).
- **SC-002**: Both planted one-429 lanes give no outage and attribute the 429 unrelated.
- **SC-003**: In every planted lane the verdict equals the shared rule's answer for the same inputs.
- **SC-004**: The view makes zero network connections and changes no file.

## Traceability

- "Confirmed incident, ambiguous feed and unrelated failures" → US1, FR-002..FR-004, SC-001.
- "Plant outage inferred from one 429" → US2, FR-004, FR-005, SC-002. One rule → FR-005, FR-006, US3, SC-003.

## Assumptions

- The failure kinds, wire-log fields, feed shape and refusals are those of MG-1351; this feature implements after it.
- "Independent failure sequence" means the wire logs are recorded by the lane and the feed by the operator, so neither
  is derived from the other; the view never fills one from the other.
