# Feature Specification: MG-1361 Catch brief connections, fit the timeout to the output limit, probe support after approval

**Feature Branch**: `feat/spec-ahead-3` (spec directory `1361-mg-1361-privacy-provider-provider-keys-and-connection-system-measure`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1361 (CAP-0075, system: measure). AC-1 a 20 ms test connection is caught (fail: polling
once per second). AC-2 long answers are not cut by a timeout after the charge (fail: a fixed 60 s timeout for every
request). AC-3 structured-output and tool support is known before the first real request (fail: probe sent before
approval)."

**Context**: Three measurements the provider path relies on. (1) The offline check that proves a program opens no
network connection samples the connection tables often, but has never been shown to catch a connection that lives only
20 ms. (2) The local model's request timeout already grows with its output limit, but Claude's is a fixed 120 s, so a
long paid answer can be cut off after it was charged. (3) Whether a provider accepts a response schema and tools is
declared from a table or assumed, never checked; checking it means sending a request, which must only happen after the
person approved contact.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: What is the fitted-timeout rule for Claude? → A: 60 s plus the output limit at 30 tokens per second, at least 120 s
  (today's default) and at most 600 s (the settings maximum); local keeps its rule (60 s plus 40 tokens per second, 300
  to 900 s). The 30 tokens per second is a conservative assumed rate, labelled "assumed" in the parameter note (FR-003).
- Q: Which timeout counts as "set by the person"? → A: One whose parameter source is an override (the settings page or an
  explicit value); a stored value with source "default" is re-derived. Stored settings files are read unchanged (FR-004).
- Q: What is the capability check request? → A: One request to the local server with a one-field response schema, one
  no-op tool and an output limit of 16 tokens; "rejected" only on the server's explicit refusal of the schema or the
  tools (HTTP 400 naming them), "unknown" on any other failure or a timeout (FR-006).
- Q: How is the 20 ms helper caught without elevation? → A: By the existing table sampling (every 5 ms), proved by a
  20 ms planted helper and a reported largest sample gap; packet capture is MG-1343's scope (FR-001, FR-002).
- Q: Is a check result kept between connections? → A: No; it belongs to the connection and is recorded in the run
  record's capability field; a new connection checks again after its own approval (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A brief connection is caught (Priority: P1)

The offline check watches a program that opens one connection and closes it after 20 ms. The check reports it.

**Why this priority**: An offline proof that misses short connections proves nothing.

**Independent Test**: A helper program that opens one loopback connection, holds it 20 ms and closes it, watched by the
offline check; a quiet helper as control.

**Acceptance Scenarios**:

1. **Given** the 20 ms helper, **When** it is watched, **Then** the check reports one violation naming its endpoint.
2. **Given** the quiet helper, **When** it is watched, **Then** the check is clean.
3. **Given** the observer could not sample at least every 10 ms during the run, **When** the run ends, **Then** the
   report says the observation was too coarse and the run is not reported clean.

---

### User Story 2 - The timeout fits the output limit (Priority: P1)

For every provider, the request timeout grows with the output limit, so a long answer has time to finish.

**Why this priority**: A paid answer cut by the timeout is money spent for nothing.

**Independent Test**: Derived parameters for Claude and local at small and large output limits, and the request timeout
of the provider chain built from them (no request is sent).

**Acceptance Scenarios**:

1. **Given** a Claude output limit of 32,000 tokens, **When** parameters are derived, **Then** the timeout is longer
   than 120 s and states the rule it came from.
2. **Given** a small output limit, **Then** the timeout is never below today's default.
3. **Given** a person's own timeout, **Then** it is kept unchanged.
4. **Given** a connection built from those parameters, **Then** its configured request timeout is the fitted one.

---

### User Story 3 - Support is known before the first real request, and only after approval (Priority: P2)

After the person approves contact with a local model, the studio checks once whether that model accepts a response
schema and tools, before the first real request, and records the result. Nothing is checked before approval. Claude is
never sent a paid check; its support stays declared from the documented table.

**Why this priority**: A first real request that fails on an unsupported schema wastes a turn; a check sent before
approval breaks consent.

**Independent Test**: A scripted local server that records requests and accepts or rejects schemas and tools.

**Acceptance Scenarios**:

1. **Given** approval, **When** the connection completes, **Then** one check request is recorded before the first real
   request, and the result (supported, rejected or unknown) is shown and stored with the connection.
2. **Given** no approval, **Then** the server records zero requests.
3. **Given** a server that rejects schemas, **Then** the stored schema support of that connection is turned off, a
   request that needs a schema is refused before sending with its reason, and the check is never resent automatically.
4. **Given** Claude, **Then** no check request is sent and the record says "declared", not "probed".

### Edge Cases

- A check request that times out: result unknown, said in words; the real request uses today's declared settings.
- A run record written before this feature: its capability field reads back unchanged ("not probed").
- A server that reports tool support in its model list: the list is used and no check request is sent for tools.
- The observer cannot read the connection tables: unavailable, never clean (today's rule).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The offline check MUST catch a connection held 20 ms, shown by a planted 20 ms helper in its self-test.
- **FR-002**: The offline check MUST report the largest gap between its samples, and MUST NOT report a run clean when that
  gap exceeded 10 ms.
- **FR-003**: Every provider's derived request timeout MUST grow with the output limit, never fall below today's
  default for that provider and never exceed the settings maximum.
- **FR-004**: A timeout the person set MUST be kept unchanged; stored settings replay unchanged.
- **FR-005**: The capability check MUST be sent only after the person approved contact with that provider, at most once
  per connection, and before the first real request.
- **FR-006**: The capability check MUST record supported, rejected or unknown per capability, and the first real
  request MUST follow it: a rejected capability turns off the stored support flag for that connection, so a request
  that needs it is refused before sending with its typed reason (the existing local-model rule), and the reason is said.
- **FR-007**: No check request is ever sent to a paid provider; its support stays declared from the documented table.
- **FR-008**: Records written before this feature MUST read back unchanged.
- **FR-009**: Tests use scripted stand-ins and loopback helpers only: no real model, zero outbound connections, no spend.

### Key Entities

- **Sample gap**: the longest time between two connection-table samples in a watched run.
- **Fitted timeout**: the request timeout derived from the output limit, with its rule.
- **Capability result**: per capability (response schema, tools): supported | rejected | unknown | declared.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The 20 ms helper is caught in 20 of 20 self-test runs on the record machine.
- **SC-002**: For a 32,000-token Claude output limit the fitted timeout is above 120 s; for every output limit it is
  between today's default and the settings maximum.
- **SC-003**: The request timeout configured on the provider chain equals the fitted timeout for every tested output
  limit (0 chains left on a fixed value).
- **SC-004**: Before approval, 0 check requests; after approval, exactly 1 before the first real request.
- **SC-005**: 0 check requests to a paid provider.

## Assumptions

- The three parts touch different areas (repo tooling, core parameters, the local provider path and its window) and
  together exceed 3 h; a split is proposed in the plan.
- Changing the run record's capability field from always "not probed" changes a contract of MG-657; old records keep their
  value.
