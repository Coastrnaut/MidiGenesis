# Feature Specification: CLI tool-loop runner (MG-1212)

**Feature Branch**: `feat/mg-1210-1214-cli-bridge` (spec folder `specs/1212-mg-1212-cli-tool-loop-runner`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "MG-1212 cli-tool-loop-runner. Run one tool loop as a single `claude -p --max-turns N` call
with the bridge, mapping turns, tool calls and stop to the loop record. Acceptance: a recorded multi-turn fake session
gives the same loop record fields as the API loop, with backend=cli. Gap analysis B3. Plus the loop turn budget (PM relay
of research C1, 2026-12-11 evening)."

## Clarifications

### Session 2026-12-11

Autonomous run (CLAUDE.md "Work autonomously"): recommended defaults, recorded as reversible lead decisions.

- Q: Which fields does the parity comparison with the API loop cover, given that call ids differ (the CLI's `mcp-<n>`
  against the API's tool_use ids)? → A: Final text, `ok`, tool names in order, executed and error flags, event notes,
  handler runs, turns used and `limitReached`; ids and usage are excluded (FR-003, SC-001).
- Q: What wall-clock limit applies when the cell sets none? → A: 900 seconds per CLI process, the same as the per-test
  bound; a cell may lower it (Edge Cases).
- Q: How are the turns of the fake counted? → A: One turn per distinct assistant message in the stream, the same rule as
  the real CLI's `num_turns`; the record keeps both when the result event reports `num_turns` (FR-003).

## User Scenarios & Testing *(mandatory)*

Users: the experiment lanes that run a CLI arm (started explicitly with `--backend cli`), and the research session that
compares CLI cells with API cells.

### User Story 1 - One CLI call runs a whole tool loop (Priority: P1)

A tool loop that the API backend runs as several requests runs on the CLI backend as one CLI process: the cell's tools are
offered through the bridge (MG-1210) and served by the host (MG-1211); the process's event stream is turned into the same
loop result the API loop gives (final text, tool log, transcript, usage, turns used, limit reached, failure).

**Why this priority**: it is the CLI arm's core; without it no tool cell can run on the CLI.

**Independent Test**: a fake CLI (a test program that behaves like the CLI and drives the real bridge) replays a recorded
three-turn tool session; the same session runs through the API loop with a scripted provider; the fields are compared.

**Acceptance Scenarios**:

1. **Given** a recorded three-turn tool session, **When** it runs through the CLI runner with the fake CLI and through
   the API loop with the scripted provider, **Then** final text, tool names and their order, executed and error flags,
   event notes, handler runs, turns used and limit flag are equal, and the CLI result is labelled `backend: cli`,
   `mock: true`.
2. **Given** a session that calls a tool on a locked track, **When** it runs through the CLI runner, **Then** the tool
   result is the same refusal as in process and nothing is applied.

---

### User Story 2 - One loop turn budget on both backends (Priority: P1)

Each cell has one loop turn budget. On the CLI it is the turn limit given to the CLI process; on the API it is the
provider-call limit of the tool loop. Every cell record holds the budget and who counted the turns (`api` or `cli`). A
comparison of an API cell and a CLI cell with different budgets is flagged as not comparable.

**Why this priority**: research C1 found the API arm failing at its loop limit after 2 requests while the CLI finished in
9-11 turns under a 40-turn limit: the two arms had different budgets and the comparison was meaningless.

**Independent Test**: a fake CLI cell and an API cell with the same budget both record it; a pair with different budgets
is flagged.

**Acceptance Scenarios**:

1. **Given** a budget of N, **When** a CLI cell runs, **Then** the CLI process receives a turn limit of N and the record
   holds `loop_turn_budget: N`, `turns_counted_by: cli`.
2. **Given** an API cell with the same budget, **When** its record is built, **Then** it holds `loop_turn_budget: N`,
   `turns_counted_by: api`, and the pair is comparable.
3. **Given** an API cell with budget 2 and a CLI cell with budget 40, **When** the pair is checked, **Then** it is flagged
   `loop_turn_budget_mismatch` and marked not comparable.

---

### User Story 3 - Stops, swaps and uncertain ends are typed (Priority: P1)

A CLI process that reaches its turn limit gives a limit-reached result (and, when the cell asks for it, one final turn
without tools by resuming the same session); one that reports a different model is refused (`cli.model_swap`); one that
ends without a final result is uncertain (`cli.uncertain`) and is never restarted automatically; an error result is a
typed failure (`cli.error`); a host stop (unknown tool, too many invalid inputs, call cap) is the loop's failure.

**Why this priority**: the no-resend, no-silent-switch and pinned-model rules apply to the CLI arm too.

**Independent Test**: fake CLI scripts for each case.

**Acceptance Scenarios**:

1. **Given** a session longer than the budget, **When** it runs, **Then** `limitReached` is true and, with the final-turn
   option, one resumed call without tools gives the final text (`final_turn: resumed_without_tools`).
2. **Given** the stream reports another model, **When** it runs, **Then** the result fails with `cli.model_swap`.
3. **Given** the process ends with no result event, **When** it runs, **Then** the result fails with `cli.uncertain` and
   the runner starts no second process.
4. **Given** the model calls an unlisted tool, **When** the bridge refuses it, **Then** the loop fails with `tool.unknown`.

### Edge Cases

- The CLI process does not start: failure `cli.start_failed`, nothing retried.
- The process exceeds its wall-clock limit: it is killed (our own child only) and the result is `cli.timeout`.
- The bridge never connects: the census records 0 offered tools and fails; the loop result carries the census failure.
- Tool results in the stream are not used as the loop's tool results: the host's record is the source of truth.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The runner MUST match the existing tool-loop runner seam (role, provider, request, tools, options) so a
  role session can use it without other changes; the provider argument is not called.
- **FR-002**: The runner MUST start one bridge host (MG-1211) on a fresh local pipe, write the bridge's MCP configuration
  into a new empty temporary folder outside the repository, and start the CLI there with: print mode, stream-json
  output, the pinned model, the turn limit, the MCP configuration with strict MCP configuration, and exactly the bridge
  tools allowed; it MUST never pass the bare-mode flag.
- **FR-003**: The runner MUST turn the stream into the loop result: final text from the result event; tool log, handler
  runs and invalid inputs from the host's record; transcript from the assistant and user events; usage summed from the
  result event when reported; turns used from distinct assistant messages; `limitReached` from the turn-limit result.
- **FR-004**: The loop turn budget MUST be one per-cell setting `loop_turn_budget` = the loop's provider-call limit
  (clamped 1..32 as on the API); it MUST be passed as the CLI turn limit and recorded with `turns_counted_by` (`cli` or
  `api`) in every cell record; a pair of records with different budgets MUST be flagged `loop_turn_budget_mismatch` and
  marked not comparable (PM relay of research C1, 2026-12-11 evening; MG-1215 exposes it as a run option).
- **FR-005**: A model in the stream that differs from the pinned model MUST fail the loop with `cli.model_swap`.
- **FR-006**: A process that ends with no result event MUST fail with `cli.uncertain`; the runner MUST never start a
  second process for the same loop except the one final turn of FR-007.
- **FR-007**: When the loop options ask for a final turn without tools and the turn limit was reached, the runner MUST
  resume the same session once with no tools offered and record `final_turn: resumed_without_tools`.
- **FR-008**: A host stop MUST become the loop's failure with the host's code.
- **FR-009**: The runner MUST produce a cell record with `backend: cli`, `mock` (true for the fake), the CLI version when
  reported, the argv with the prompt replaced by its hash, `loop_turn_budget`, `turns_counted_by`, the tool census
  (MG-1213) with the session-start tool list, and the divergences (strict schemas not enforced, whole-loop call cap,
  final turn by resume, turn counting by the CLI, transcript granularity).
- **FR-010**: The child environment MUST be built from an allow-list (no API key, auth token, base URL or cloud-provider
  variable is copied); the runner MUST read no credential file.

### Key Entities

- **Runner options**: CLI program (and leading arguments), bridge command (and leading arguments), pinned model, mock
  flag, wall-clock limit, extra environment for tests.
- **CLI loop record**: see contracts/cli-loop-record.md.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the recorded three-turn session, 100% of the compared loop fields equal the API loop's.
- **SC-002**: Every CLI and API record built in the tests holds `loop_turn_budget` and `turns_counted_by`; 100% of
  mismatched pairs are flagged.
- **SC-003**: Each typed stop (limit, swap, uncertain, unknown tool) gives its code in 100% of the scripted cases, with 0
  automatic restarts.
- **SC-004**: 0 real CLI processes and 0 provider requests in the tests (fake CLI only, `mock: true`).

## Assumptions

- Owner ruling on the CLI defaults (relayed by the PM about 17:40 EST on 2026-12-11, verbatim "yea approved as
  recommended"): the CLI runs only in lanes started with `--backend cli`, the cell record logs the CLI host and auth mode,
  and the in-app path never uses the CLI (Q2); a lane stops when weekly usage rises 5 points or reaches 85%, and each cell
  has a turn and time cap (Q3; this runner provides the per-cell turn and time caps, the lane stop is MG-1215's); a switch
  to the CLI happens only when the protocol names it, announced and logged, with the refused cell becoming attempt 2 of
  the same cell (Q4; not inside this runner); CLI cells are a separate arm, never pooled, with the CLI version recorded
  per cell (Q5); Claude Code's stored credentials are never touched (Q6); transcripts go only to out/ run folders, never
  committed, with hashes recorded (Q7; this runner keeps no transcript file); research v2's isolation flags are used and
  recorded on every cell (Q8; the record holds the argv).
- Group A's CLI invoker and stream parser (MG-1206/1207, developed in another slot) are not on this branch. The runner
  uses an interim invoker seam and a minimal stream reader written against the gap analysis contracts; when MG-1206/1207
  land, the runner switches to them (recorded divergence, ledger note).
- Isolation flags beyond FR-002 (built-in tools off, setting sources, nonessential traffic, session persistence) are
  added by MG-1215 from research v2's list; the runner passes extra arguments it is given and records them.
