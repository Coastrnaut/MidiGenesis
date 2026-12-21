# Feature Specification: Bounds and separate counts for requests to AI providers

**Feature Branch**: `feat/g-privacy`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3799 (split from MG-2623; source R8-350, residual after MG-660). The list of allowed provider hosts cannot
be bypassed through an allowed host, redirects included. The input sent so far is bounded before each request, and cut
text is reported per model with the number it is counted against. Text replaced before sending, the check of the local
server address and the number of network requests really started are reported separately for every supported route.

Words used here:

- **Route**: a way to reach a model. The supported ones are the Claude API, a local model server and the Claude Code
  program.
- **Prepared request**: a request that passed through the privacy step. It may still be refused before it is sent.
- **Cut**: text of a prepared request that was longer than the limit and lost its end.
- **Bind check**: the check that the address used for a local model server is on this computer only. It does not say where
  that server listens.

## Clarifications

### Session 2026-12-21

Answered with documented defaults, as the runbook allows for reversible choices.

- Q: Is "truncation" the cut input or an answer that stopped at its length limit? → A: The cut input. Answers that stop early are already recorded with each call.
- Q: Against which number are cut requests counted? → A: Prepared requests of the same model, because the cut happens there, also when the request is refused afterwards.
- Q: What does the bind check show when a route used two servers? → A: The worse finding: one server that is not on this computer only makes the route "not this computer only".
- Q: Does "this computer only" say where the server listens? → A: No, only which address this program used. The window's wording says "address used".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An allowed host cannot lead anywhere else (Priority: P1)

A person allows one provider host. Whatever that host answers, and however an address is written, nothing is sent to any
other host.

**Why this priority**: a bypass would send a song and a key to an unknown party.

**Independent Test**: `backlog.r8_350.ac02_allowlist_no_bypass`, with stand-in servers on this computer that count the
connections they get.

**Acceptance Scenarios**:

1. **Given** an allowed host that answers with a redirect to another host, **When** a request is sent on the Claude or
   the local route, or the key check or the local model list is asked for, **Then** the other host gets no connection,
   the allowed host gets one request, and a failure is reported.
2. **Given** a redirect to another address of the allowed host itself, **When** a request is sent, **Then** it is not
   followed either.
3. **Given** addresses that only look like the allowed host (its name before an `@`, its name as the start of a longer
   name, another port, an unencrypted address), **When** they are checked, **Then** each is refused before anything is
   looked up or opened.
4. **Given** an allowed host whose name leads to an address inside a private network, **When** a request is sent,
   **Then** it is refused before a connection is opened.

---

### User Story 2 - The input of a session has a limit that holds before each request (Priority: P1)

A person sets a limit on input. Each request is measured before it is sent, together with what was already used. One
that would cross the limit is not sent. The person can also see for how many requests to each model text was cut.

**Why this priority**: in a tool conversation each request repeats the earlier ones, so input grows faster than expected.

**Independent Test**: `backlog.r8_350.ac03_cumulative_input_bound`.

**Acceptance Scenarios**:

1. **Given** an input limit that two requests fit under and three do not, **When** three are sent on the Claude route and
   on the local route, **Then** the third is refused with a reason, and the stand-in server got two.
2. **Given** a first request larger than the limit, **When** it is sent, **Then** it is refused and nothing was
   contacted.
3. **Given** three requests to model A, one of them cut, and one uncut request to model B, **When** the report is read,
   **Then** it says 1 of 3 for A and 0 of 1 for B, and gives no total over both.
4. **Given** a cut request that the input limit then refuses, **When** the report is read, **Then** it still counts as
   prepared and cut, and no network request is counted for it.

---

### User Story 3 - Three separate figures for each route (Priority: P2)

The provider window shows, for each route used since the program started, how much text was replaced, what the bind check
found, and how many network requests were really started. A figure that cannot be measured is called "not counted".

**Why this priority**: one combined figure can look right while one route has no figure at all.

**Independent Test**: `backlog.r8_350.ac04_separate_counts_per_route`.

**Acceptance Scenarios**:

1. **Given** a request with an e-mail address on the Claude route and a clean one on the local route, **When** the report
   is read, **Then** Claude has 1 replacement and local has 0, and each has 1 network request.
2. **Given** a request that is refused before sending, **When** the report is read, **Then** its route has 0 network
   requests.
3. **Given** a request on the Claude Code route, **When** the report is read, **Then** its network requests are "not
   counted", with the reason that the program makes its own connections. It is never 0.
4. **Given** a local server on this computer, one on an approved address of the local network, and the Claude API,
   **When** the report is read, **Then** the bind check says "this computer only", "not this computer only" and "does
   not apply".
5. **Given** the provider window, **When** no request was made, **Then** it says so; after a check it shows the three
   figures of that route in words.

### Edge Cases

- A redirect without a target, or with a broken one, is refused like any other.
- Two routes used at the same moment: each request counts only its own network requests.
- An answer from a stand-in inside the program counts 0 network requests, because none was started.
- A request refused before the privacy step is not a prepared request and changes only the count of network requests,
  by 0.
- A local route that used one server on this computer and one elsewhere shows the worse finding.
- A request repeated after a rate limit is one prepared request; each repeat that starts counts as a network request.
- The report is kept in memory only and is empty after a restart.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A redirect MUST never be followed on any route, whether its target is allowed or not.
- **FR-002**: An address MUST be refused before any lookup or connection unless scheme, exact host and port are allowed.
- **FR-003**: Before each request, its estimated input plus the input already used MUST be compared with the input limit;
  a request over it MUST NOT be sent, and the refusal MUST name the limit.
- **FR-004**: For each route and model, the number of cut requests MUST be reported together with the number of prepared
  requests. Figures of different models MUST NOT be added up.
- **FR-005**: For each route, replacements, the bind check and the started network requests MUST be separate figures.
- **FR-006**: A figure that cannot be measured MUST be reported as "not counted" with a reason, never as 0. A route that
  was not used MUST NOT be listed.
- **FR-007**: The number of network requests MUST be the number the program really started, counted where they start,
  not the number planned.
- **FR-008**: The provider window MUST show the report in words.
- **FR-009**: The report MUST hold counts, route names and model names only: no text, address, key or key hint.
- **FR-010**: Offline start, consent questions and limits MUST stay as they are.

### Key Entities

- **Send report**: one entry per route: models (name, prepared, cut), replacements, bind check, network requests.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all bypass attempts of the test, hosts that are not allowed get 0 connections.
- **SC-002**: 0 requests over the input limit reach a server on the two routes that can be measured.
- **SC-003**: Every used route has three figures; the one that cannot be measured is named as such in 1 of 1 cases.
- **SC-004**: Each planted fault of the ledger (a followed redirect, a sent request over the limit, a combined figure)
  makes the matching test fail.

## Assumptions

- The input estimate is the existing one. It is an estimate made before sending; after an answer the input the provider
  reports is used instead.
- With no limit set by the person, there is no input limit, as today. The provider window offers one limit on input and
  output together; it holds before each request in the same way.
- Cut answers of a model are a different subject; this feature counts cut input.
- Batch sending has no live route yet (MG-3801) and is not listed.
- The key check and the local model list carry no song text. They are bound by User Story 1 but are not part of the report,
  which counts requests to a model.
- Checks use stand-ins on this computer. No provider is contacted.
