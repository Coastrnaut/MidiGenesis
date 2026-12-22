# Feature Specification: The offline probe flags any listener of the MCP server, loopback included (MG-3079)

**Feature Branch**: `feat/r7-g001-privacy`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3079, a rule-8 addition to the passed MG-184 (MCP stdio transport; specs/184-mg-184-mcp-stdio-transport, FR-001:
the server serves MCP over standard input and output only, with no listener or socket). AC-1 (research_a R-IDEA-23204): the
offline probe flags only non-loopback listeners and connections, so a loopback-only listener in the MCP server would not fail
any test.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Does the listener rule apply to the other smoke steps (command line, studio)? → A: Not in this feature: only the MCP step,
  which MG-184 promises is stdio only; the studio may use loopback for the local model server. Other steps can adopt the option later.
- Q: How does the test show that the rule, and not chance, catches the listener? → A: The same planted child runs twice: flagged
  with the rule, clean without it; the mode fails unless both hold.
- Q: Is a listener of the end-to-end harness (not the server) also a violation? → A: Yes; the whole watched process tree counts,
  as for every probe rule; the harness talks to the server through pipes only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A listener in the MCP server fails a test, even on loopback (Priority: P1)

A maintainer relies on the release checks to prove the MCP server only talks over standard input and output. If someone adds a
listening socket bound to 127.0.0.1, a check must fail.

**Why this priority**: a loopback listener is reachable by any local program; MG-184 promises none exists.

**Independent Test**: run the MCP end-to-end exchange under the probe with the listener rule on (clean), then run a planted child
that opens a loopback listener under the same rule (flagged).

**Acceptance Scenarios**:

1. **Given** the built MCP server, **When** its end-to-end exchange runs under the probe with the listener rule, **Then** no
   listener and no bound UDP socket is seen and the check passes.
2. **Given** a planted child that listens on 127.0.0.1, **When** it runs under the same rule, **Then** the listener is a violation
   and the check reports it.
3. **Given** the old rule (only non-loopback listeners flagged), **When** the planted child runs, **Then** it passes; the mode
   requires this contrast and fails, naming the case, when the planted child is clean under the rule.

### User Story 2 - The rule is available to every probe run (Priority: P2)

A maintainer can turn the listener rule on for any watched command.

**Why this priority**: other stdio-only programs can be held to the same promise later without code changes.

**Independent Test**: `watch --deny-listeners -- <child seeded>` exits with a violation; `watch --deny-listeners -- <child quiet>`
is clean.

**Acceptance Scenarios**:

1. **Given** the watch mode with the listener rule, **When** a child opens a loopback listener, **Then** the run fails with the
   listener listed as a violation.
2. **Given** the listener rule and loopback allowed, **When** a child only connects to a loopback port it did not open, **Then**
   the run is clean.

### Edge Cases

- A bound UDP socket on loopback counts as a listener under the rule.
- A loopback client connection (to a port the program did not open) stays allowed under the rule.
- Without the rule, existing behaviour and reports are unchanged.
- The connection tables cannot be read: the result is "observer unavailable", never clean (existing rule).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With the listener rule on, every listening TCP socket and every bound UDP socket of the watched program tree, on any
  address including loopback, MUST be a violation.
- **FR-002**: With the listener rule on and loopback allowed, a loopback client connection MUST NOT be a violation.
- **FR-003**: The watch mode MUST accept a `--deny-listeners` option; reports MUST record whether the rule was on.
- **FR-004**: The release offline smoke MUST run its MCP step with the listener rule on.
- **FR-005**: A new probe mode MUST run four cases and pass only when all hold: (1) exchange: the MCP end-to-end exchange under
  the rule is clean; (2) planted: a child that listens on loopback, under the rule, has a listener violation; (3) contrast: the
  same child without the rule (loopback allowed) is clean; (4) client: a child that only connects to a loopback port opened
  outside the watched tree is clean under the rule. It is registered as test `backlog.r_idea_23204.ac01`.
- **FR-006**: The probe's self-test MUST include planted cases: a loopback listener is a violation only with the rule; a loopback
  client connection is never one when loopback is allowed.
- **FR-007**: Without the rule, every existing probe mode MUST behave and report as before.

### Key Entities

- **Listener rule**: on or off per watched command; when on, any listening or bound socket is a violation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The MCP exchange under the rule shows 0 listeners and 0 violations (1 of 1 run).
- **SC-002**: The planted loopback listener is flagged under the rule (1 of 1) and is not flagged without it (1 of 1).
- **SC-003**: The existing probe tests `governance.offline_probe_selftest` and `governance.offline_probe_negative` keep passing
  unchanged, and `release.offline_smoke` passes with the rule on its MCP step.

## Assumptions

- Loopback test sockets only; nothing reaches the network. No real provider, key or model is involved; the MCP exchange uses
  the existing offline end-to-end harness.
- The observer reads the connection tables on Windows (and Linux /proc); the new test is registered where the observer works on
  the platform of record, Windows.
- The probe watches the MCP end-to-end harness and the server it starts as one process tree, as the smoke does today.
