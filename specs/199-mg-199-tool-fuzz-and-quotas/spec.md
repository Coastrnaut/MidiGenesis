# Feature Specification: MG-199 Tool fuzz and quotas

**Feature Branch**: `worktree-agent-aaa4b5b3f3248b5cd` (spec directory `199-mg-199-tool-fuzz-and-quotas`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-199 Tool fuzz and quotas: Bound request size, event counts, candidate count, concurrency, time and
outputs. Acceptance: Adversarial JSON and timeout fixtures."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: Are quota refusals protocol errors or tool results? → A: Tool results with `isError: true` and a text starting with the
  `mcp.quota.*` code (like permission denials), so a model sees and can react to them; nothing runs; audit decision `throttled`.
- Q: How is the session of a call identified? → A: By the call's `session_id` argument when it names an open session; other calls
  count only against the server-wide bucket.
- Q: What does the fuzz harness cover? → A: Every registered tool, 48 argument sets each from a fixed seed (199), in four modes
  (valid with real session/project/candidate ids, boundary values, invalid values, adversarial structures), run through
  `McpServer::handle` with candidate.write and export.render granted and quotas raised so nothing is throttled; a smaller pass
  (8 per tool) runs in the Qt-free core check.
- Q: Do the typed registry codes change existing goldens? → A: Yes, the legacy golden's invalid-arguments result text gains the
  prefix `mcp.tool.invalid_arguments: `; it is refreshed with the documented procedure and reviewed.
- Q: How is the timeout fixture made deterministic? → A: A server whose tool budget is already expired (negative budget) must
  answer any tool call with `mcp.tool.timeout`; plus a real heavy call (evolution search) under a 1 ms budget must answer either a
  result or `mcp.tool.timeout`, never hang.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every tool survives hostile arguments (Priority: P1)

A model connected to the server may send any arguments to any tool, including malformed, oversized, out-of-range or deliberately
adversarial values. Whatever it sends, the server answers each call with either a valid result or a typed error that names what
went wrong, never crashes, never hangs beyond its time budget and never returns an unbounded result.

**Why this priority**: Robustness of every tool is the feature's main acceptance (threat T05: flooding or malformed tool requests).

**Independent Test**: For every registered tool, run a fixed, seeded set of generated argument sets (valid, boundary and invalid
values derived from the tool's own input contract, plus a corpus of adversarial JSON) through the full request path; count crashes
(must be 0), untyped errors (must be 0), oversized outputs (must be 0) and calls exceeding the time budget (must be 0).

**Acceptance Scenarios**:

1. **Given** any registered tool and any generated arguments, **When** it is called, **Then** the reply is a well-formed result that
   conforms to the tool's output contract, or an error result whose text starts with a stable error code.
2. **Given** an adversarial JSON line (deep nesting, huge numbers, invalid escapes, lone surrogates, duplicate keys, wrong types,
   oversized strings), **When** it is sent, **Then** the server returns the documented protocol or tool error and keeps serving.
3. **Given** a tool whose work exceeds its time budget, **When** it is called, **Then** a typed timeout error is returned.

### User Story 2 - Per-session quotas and rate limits (Priority: P1)

A runaway client loop must not monopolize the server. Each session has a bounded number of tool calls and a call rate limit; the
whole server also has a rate limit (so closing and reopening sessions does not reset protection). When a limit is reached the
call is not run and the client receives a clear error naming the limit and when to retry.

**Independent Test**: With a controllable clock, issue calls in a session until the burst is used; the next call is refused with a
rate-limit error and a retry hint; advancing the clock refills; the session total refuses further calls with a quota error; other
sessions are unaffected by one session's per-session limits; refused calls run nothing and are audited.

**Acceptance Scenarios**:

1. **Given** a session that used its burst, **When** it calls again immediately, **Then** the call is refused with
   `mcp.quota.rate_limited` and a retry-after value in milliseconds.
2. **Given** a session that used its total quota, **When** it calls again, **Then** the call is refused with
   `mcp.quota.session_exhausted` until the session is closed.
3. **Given** arguments larger than the argument size bound, **When** the call arrives, **Then** it is refused with
   `mcp.quota.arguments_too_large` before validation.

### User Story 3 - Documented bounds (Priority: P2)

Operators can read every bound (message size, argument size, events per score, generated notes, candidates per session, sessions,
concurrency, time budget, result size, quotas and rates) in one table with the test that proves each.

### Edge Cases

- Calls that name no session count only against the server-wide rate limit.
- A call naming an unknown session counts against the server-wide limit; it is then refused by the tool as usual.
- Quota bookkeeping for closed sessions is discarded; at most the session limit plus one record is kept.
- Denied (permission) calls do not consume quota; throttled calls do not consume tokens.
- Clock going backwards (monotonic clock assumed) is not possible; refill is computed from elapsed monotonic time.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every tool error result MUST start with a stable dotted code and `: ` (`mcp.<area>.<reason>` for server and registry errors; core codes such as `gen.*` passed through by tools keep their module prefix); argument validation failures, internal
  errors, timeouts and output-contract failures of the registry MUST carry `mcp.tool.invalid_arguments`, `mcp.tool.internal_error`,
  `mcp.tool.timeout` and `mcp.tool.bad_output`.
- **FR-002**: A seeded, bounded fuzz harness MUST call every registered tool with arguments derived from its input contract (valid,
  boundary, invalid, adversarial) through the full server path, asserting: no crash or escaped exception, reply is well-formed,
  result size within the result bound, error text typed, valid results conform to the output contract, each call within the time
  budget plus a margin.
- **FR-003**: An adversarial JSON fixture (one request per line with its expected outcome) MUST be replayed with the expected
  protocol error code or typed tool error and the server serving the next line.
- **FR-004**: A timeout fixture MUST show a typed `mcp.tool.timeout` error when the budget is exceeded.
- **FR-005**: The server MUST enforce, before running a tool: argument size bound, a server-wide token bucket, a per-session token
  bucket and a per-session call total, refusing with `mcp.quota.arguments_too_large`, `mcp.quota.rate_limited` (with
  `retry after N ms`) or `mcp.quota.session_exhausted`; refused calls run nothing, consume nothing and are audited with decision
  `throttled`.
- **FR-006**: Quota limits MUST be configurable by the embedding application and readable by clients through a read-only tool
  (`workspace.quota`) reporting remaining calls and tokens for a session.
- **FR-007**: The bounds table MUST be documented with the test that proves each bound; threat T05's planned mitigation MUST be
  marked implemented citing registered test names.

### Key Entities

- **QuotaPolicy**: argument byte bound, server rate (per minute) and burst, session rate and burst, session call total.
- **QuotaState**: per-session tokens, last refill time, calls used; server tokens.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of registered tools are fuzzed with at least 40 generated argument sets each; 0 crashes, 0 untyped errors,
  0 oversized results, 0 calls over budget.
- **SC-002**: 100% of the adversarial fixture lines produce their expected outcome and the server answers the following line.
- **SC-003**: Quota refusals happen exactly at the configured burst and totals (off-by-one free) in a deterministic clock test.
- **SC-004**: The threat register has no planned MG-199 mitigation left and the threat check passes.

## Assumptions

- Concurrency is 1 by construction: the stdio server reads one line, answers it, then reads the next; no tool runs in parallel
  (documented as a bound, tested by the interactive check).
- Default quotas (reversible): argument bound 512 KiB; server 600 calls per minute with burst 120; session 240 per minute with
  burst 60; session total 5000 calls. They exceed any observed interactive client use (the real Claude Code session made 6 calls).
- Fuzz seeds are fixed so runs are reproducible; fuzzing is bounded in count, string length and depth.
