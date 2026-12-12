# Feature Specification: MG-1207 CLI stream-json parser

**Feature Branch**: `feat/mg-1205-1209-cli-adapter` (group A of the Claude Code CLI experiment backend, MG-1205..1209)

**Created**: 2026-12-11

**Status**: Draft

**Input**: Ledger entry MG-1207 (predecessor MG-1205). Scope: parse `claude -p` stream-json into the provider's message,
tool-call, usage and stop events with a stop_reason equivalent. Acceptance: recorded streams parse to the expected
events; truncated or malformed streams give a typed parse failure. Sources: gap analysis
docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md (feature A3, sections 2.2-2.4) and research
amendment v2 (research/paper f663de224, sections 3 and 4: the init-event void rule and the per-cell record fields).

## Clarifications

### Session 2026-12-11

- Q: When a void rule and an error ending both apply, which failure does the parser report? → A: The void and refusal rules win, in this order: malformed line, no init, isolation void, auth source, model swap, then the result-based endings; the cell is then not started, never a study failure.
- Q: Does the parser accept a stream whose result reports success but whose last assistant message is a tool call with no text? → A: Yes; text comes from the result text (may be empty) and tool calls from the last assistant message; the caller decides what an empty reply means.
- Q: Are tool names in the init event compared exactly or without case? → A: Exactly (Claude Code tool names are case-sensitive); MCP tools appear as mcp__<server>__<tool> and count as allowed only when listed in the expectations.
- Q: Is the usage-limit match done on the result text only? → A: On the result text and on an assistant text of an error result, case-insensitively, on the three phrases of the Assumptions section; a 429-style rate-limit text without those phrases stays cli.error_result and never switches anything.
- Q: Does the parser keep the raw stream? → A: No; it keeps only counts and the CLI record; the caller hashes and stores the raw stream per owner Q7.

## Background

Claude Code in print mode with `--output-format stream-json` writes one JSON object per line: a `system/init` event
describing the session (model, tools, MCP servers, plugins, how it authenticated, its version), `assistant` and `user`
messages as the conversation goes on, possibly hook events, and one final `result` event with the outcome, usage and
Claude Code's own cost estimate. The parser turns those lines into the same response shape the rest of MidiGenesis
uses for the Claude Messages API (text, tool calls, usage, model, stop reason, typed failure) plus a CLI record that
holds what only the CLI reports.

It also applies research's init-event void rule: a cell is void (treated as not started) when the init event shows
anything the isolation did not allow: a tool outside the cell's tool set, a plugin, an MCP server other than the
allowed ones, a hook event anywhere in the stream, or a model other than the pinned one.

Names used below:
- **stream**: the bytes Claude Code wrote to its standard output for one run.
- **expectations**: what the caller allowed for this cell: the pinned model id, the allowed tool names and the allowed
  MCP server names.
- **CLI record**: the parse result's CLI-only facts: session id, CLI version, init model, served models, auxiliary
  models, auth source, init tools, MCP servers, plugins, hook event count, number of turns, permission denials, result
  subtype, Claude Code's cost estimate, whether the stop reason was inferred, and line counts.
- **void**: a parse result whose failure says the isolation was broken; the cell counts as not started and is never
  analysed.

## Owner rulings that apply (2026-12-11 ~17:40 EST via the PM, verbatim "yea approved as recommended")

- **Q3**: no dollar cap: Claude Code's `total_cost_usd` is recorded as `cost_estimate_usd` (an estimate on a
  subscription, never booked as spend) and never used as a stop rule by this parser.
- **Q5 (strict)**: CLI cells are a separate arm; the CLI version from the init event is part of every CLI record.
- **Q6**: the parser never reads a credential file; it records only the auth source label the CLI reports (for example
  `none`), never a key or token.
- **Q8**: the isolation is checked on every cell through the init-event void rule.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Turn a finished stream into a response (Priority: P1)

The CLI provider (MG-1208) and later the tool loop (group B) hand the stream of one run to the parser and get a response
with the reply text, usage, model and stop reason, exactly like an API response, plus the CLI record.

**Why this priority**: no CLI cell can be recorded without it.

**Independent Test**: parse the recorded success fixture and compare every field.

**Acceptance Scenarios**:

1. **Given** the success fixture (init, one assistant text message, a success result), **When** it is parsed with the
   pinned model `claude-opus-5-5`, **Then** the response is ok with text `Fake plan text for tests.`, stop reason
   `end_turn`, usage input 120 / output 8 reported, model `claude-opus-5-5`, request id equal to the session id, provider
   name `claude-code-cli`; the CLI record holds CLI version `0.0.0-fake`, auth source `none`, 1 turn, cost estimate
   0.0012, result subtype `success`.
2. **Given** a stream with an assistant message that holds tool calls (`tool_use` blocks) and the tool results in a
   following user message, **When** parsed, **Then** the tool calls of the last assistant message appear in the
   response with id, name and input, and the turn count comes from the result.
3. **Given** a result without `stop_reason`, **When** parsed, **Then** the stop reason is taken from the last assistant
   message, or else `end_turn`, and the record marks it inferred.

---

### User Story 2 - Map every error ending to a typed failure (Priority: P1)

**Why this priority**: a lane must stop, retry or record exactly per kind; a usage limit must stop the CLI lane.

**Acceptance Scenarios**:

1. **Given** a result with subtype `error_max_turns`, **Then** the failure is `cli.max_turns` (limit exceeded).
2. **Given** a result with subtype `error_during_execution`, **Then** `cli.execution_error` (server error kind).
3. **Given** a result with subtype `error_max_budget_usd`, **Then** `cli.max_budget` (limit exceeded); this backend never
   sets a dollar cap, so it is recorded, not expected.
4. **Given** a result with `is_error` true whose text says the usage limit was reached (for example "usage limit reached"
   or "hit your limit"), **Then** `cli.usage_limit` with the spend-limit kind, so the lane stops (never a switch).
5. **Given** a result with `is_error` true and any other text, **Then** `cli.error_result`.

---

### User Story 3 - Refuse broken, truncated or non-isolated streams (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a stream that ends without a result event (truncated), **Then** the failure is `cli.uncertain`: the run
   started but its outcome is unknown and it is never resent automatically.
2. **Given** a line that is not a JSON object, **Then** the failure is `cli.malformed` (malformed response kind), naming
   the line number but never its content.
3. **Given** an init model different from the pinned model, or an assistant message from another model, **Then**
   `cli.model_swap`.
4. **Given** an init event whose tools hold a tool not in the expectations (for example `Bash` or `Agent`), or a non-empty
   plugins list, or an MCP server other than the allowed ones, or any hook event in the stream, **Then** the cell is void:
   `cli.isolation_void` (policy refused kind), naming which rule broke.
5. **Given** an init event whose auth source is not `none` (for example `ANTHROPIC_API_KEY`), **Then**
   `cli.api_key_source` (policy refused): the run would bill an API key.
6. **Given** a stream with no init event before the first assistant message, **Then** `cli.isolation_void` (the isolation
   cannot be checked).

### Edge Cases

- Empty stream: `cli.uncertain`.
- Blank lines and trailing CR characters are ignored.
- Unknown event types (for example `rate_limit_event` or future types) are counted and ignored.
- `modelUsage` keys other than the pinned model (small models Claude Code uses for its own housekeeping) are recorded as
  auxiliary models and do not fail the cell; their tokens are not added to the pinned model's usage.
- Usage preference: `modelUsage` of the pinned model, else the result's `usage`, else the sum of assistant usage; with
  none of these, usage is reported as not reported (never as zero).
- A `thinking` block in an assistant message is ignored (its text is never returned or stored).
- More than one result event: the first one is used and the rest counted as unexpected.
- A stream larger than 64 MiB is refused as malformed before parsing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The parser MUST read the stream line by line, skipping blank lines and a trailing CR, and refuse any other
  line that is not a JSON object with `cli.malformed`, naming only the line number.
- **FR-002**: The parser MUST take from the init event: session id, model, tools, MCP server names, plugins, auth source
  (`apiKeySource`) and CLI version (`claude_code_version`), and MUST require an init event before the first assistant
  message.
- **FR-003**: The parser MUST apply the void rule (FR-002 data against the expectations): tools subset of the allowed
  tools, plugins empty, MCP servers subset of the allowed servers, no hook event anywhere (`system` events whose subtype
  starts with `hook`, or any event type starting with `hook`), else `cli.isolation_void` naming the rule
  (`tools`, `plugins`, `mcp_servers`, `hook_event`, `no_init`).
- **FR-004**: The parser MUST refuse a model mismatch (init model or any assistant message model differs from the pinned
  model) with `cli.model_swap`, and an auth source other than `none` with `cli.api_key_source`.
- **FR-005**: For assistant messages, the parser MUST collect text blocks and `tool_use` blocks (id, name, input
  object) and keep the last message's text and tool calls and its `stop_reason`; `thinking` blocks MUST be ignored.
- **FR-006**: From the result event, the parser MUST take subtype, is_error, result text, num_turns, session id,
  total_cost_usd (as `cost_estimate_usd`), usage, modelUsage, permission_denials (count) and stop_reason.
- **FR-007**: The response text MUST be the result text on success, else the last assistant text; the stop reason MUST be
  the result's `stop_reason`, else the last assistant message's, else `end_turn` with the record marking it inferred.
- **FR-008**: Error endings MUST map as: `error_max_turns` -> `cli.max_turns` (limit exceeded); `error_max_budget_usd` ->
  `cli.max_budget` (limit exceeded); `error_during_execution` -> `cli.execution_error` (server error); `is_error` with a
  usage-limit text -> `cli.usage_limit` (spend limit, not retryable); other `is_error` -> `cli.error_result` (server
  error); no result event -> `cli.uncertain` (malformed response, not retryable).
- **FR-009**: Usage MUST follow the preference of the Edge Cases section, with cache read and write tokens kept and
  `reported` false when no usage was found.
- **FR-010**: Every response MUST carry provider name `claude-code-cli`, provider kind Claude, the served model, the
  session id as request id, and `isMock` as given by the caller.
- **FR-011**: The CLI record MUST be serialisable as JSON (schema `mg.claude_cli.stream_record/1`) with the fields of the
  "CLI record" definition, `backend: "cli"`, `cost_basis: "estimate_subscription"` and `mock`. The per-cell fields of amendment v2 section 4 that
  the stream does not hold (command line hash, isolation flags, auth mode, binary hash, transcript hash) are added by
  the CLI provider (MG-1208) when it writes the cell record.
- **FR-013**: When several rules apply, the parser MUST report the first in this order: `cli.malformed`, void with rule
  `no_init`, the other void rules (`tools`, `plugins`, `mcp_servers`, `hook_event`), `cli.api_key_source`,
  `cli.model_swap`, the result endings of FR-008, `cli.uncertain`.
- **FR-012**: The parser MUST be Qt-free (core library), start nothing, read no file and print nothing.

### Key Entities

- **CliExpectations**: pinned model, allowed tools, allowed MCP servers.
- **CliStreamRecord**: the response plus the CLI record fields (see Names).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every group A fixture parses to its expected response or failure code (100% of fixtures, at least 12).
- **SC-002**: Each of the 5 void rules and the auth-source rule is triggered by exactly one planted fixture and named in
  the failure.
- **SC-003**: No parse result or record ever contains the text of a malformed line, a thinking block or a credential.
- **SC-004**: Parsing a 1 MiB stream takes under 1 second.

## Assumptions

- Key names follow research.md R4 of spec 1205 and the amendment v2 section 4; they are confirmed on the first
  dev-fixture cell, and any change becomes a new fixture version.
- The usage-limit message text is matched case-insensitively on "usage limit", "hit your limit" and "limit reached", in
  the result text of an error result and in the text of the last assistant message of that stream.

## Out of Scope

- Starting the process (MG-1206), the provider and record writing to disk (MG-1208), tool loops (group B).
