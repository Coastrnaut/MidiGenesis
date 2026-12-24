# Feature Specification: The tool loop's turn limit holds in every order of arrival (MG-4433)

**Feature Branch**: `feat/mg-4369-no-silent-repeat` (on top of MG-4369, no branch of its own)

**Created**: 2026-12-23

**Status**: Draft

**Input**: User description: "MG-4433: the tool loop's turn limit holds in every order of arrival." Source: the lead's
ruling of 2026-12-23 on the red `test_cli_tool_loop turnBudgetHoldsWithoutMaxTurns` in
C:/GIT/MidiGenesis-tmp/mg4119-logs/mg4369-tests-3.log (2 tool calls run with a budget of 1, under load; 3 of 3 green when
run alone): "under load a tool call beyond the turn limit really runs".

## Background

A tool loop of mg_real_run (the experiment lanes) lets Claude Code use the cell's tools through the tool bridge, for a set
number of turns. When nothing confirms Claude Code's own turn limit (`--max-turns`), the runner keeps the limit itself
(MG-4116, `enforced_by_parent`): it reads Claude Code's stream and ends the program after the last turn of the budget, so
a tool call sent after that turn is never run.

Claude Code reaches the runner on two separate channels: the stream of what it says and does, and the tool bridge that
carries each tool call. The two are not ordered with each other. When the runner is busy, a tool call can arrive on the
bridge before the stream line that ends the budget has been read. The runner then serves the call, and a tool runs past the
limit. The API tool loop, which the CLI loop must match, never runs that call.

## Clarifications

### Session 2026-12-23

Autonomous run (lead's standing rule): each answer is the recommended default, recorded here.

- Q: How does the runner know which tool call the stream has shown? → A: By count, in order. The n-th tool call (or
  refused tool) on the bridge belongs to the n-th tool use the stream has shown within the budget. The bridge carries no
  id of the stream's tool use, so the count is the only link. Claude Code's print mode shows a tool use in the stream
  before it runs it (assumption, below).
- Q: What happens to a tool call that the stream has not shown yet? → A: It is held: not answered, not run, and not
  dropped. The runner keeps reading the stream. When the stream shows the tool use within the budget, the call is served;
  when the stream ends the budget first, the program is ended and the held call is never run.
- Q: What if the stream never shows the call? → A: The call stays held until the run's own wall-clock limit ends the
  program (as today for a program that hangs); it is never run, and the loop record says `stop` `timeout` with the failure `cli.timeout`. No new limit.
- Q: Does this change the loop when Claude Code keeps the limit itself (`--max-turns` confirmed)? → A: No. There Claude Code
  ends the turns itself, and the bridge is served as today.
- Q: How is the bad order tested? → A: The stand-in for Claude Code gets a setting that sends each tool call on the bridge
  first and writes the stream lines before it only afterwards. That order is always the same, not a matter of load or luck.
  The test is not marked to run alone as a cure. Nor is a longer wait in the runner a cure: it reads the stream longer but
  orders nothing.
- Q: Should the loop record say that a call waited for its stream line? → A: Yes: the loop record gets `calls_held`, the
  number of tool calls that arrived before the stream had shown them (mostly 0 in the usual order; above 0 under load). The forced-order test checks
  that it is above 0, so the test proves the bad order really happened and did not pass by luck.
- Q: How long does the stand-in wait before it writes the held-back lines? → A: The setting's value, in milliseconds (the
  test uses 3000): it sends the call, waits that long for the answer, and then writes the stream lines before that call;
  then it waits for the answer as usual. A runner that holds the call never answers before the lines, so the passing side
  does not depend on timing. A runner without the hold answers within the wait (serving a call takes milliseconds, far
  under 3 seconds), so the planted fault is seen.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No tool runs past the turn limit (Priority: P1)

Research runs an experiment lane whose tool loop has a budget of N turns, with Claude Code keeping no limit of its own. Even
when the machine is busy and the tool call arrives before the stream line that ends the budget, the loop runs exactly the
tool calls the API loop runs for the same session: none after the budget's last turn.

**Why this priority**: A tool past the limit is a call the experiment's design did not allow: its result enters the record,
it may stage a change, and the CLI arm no longer matches the API arm it is compared with.

**Independent Test**: The stand-in sends every tool call before the stream lines that come before it. With a budget of 1
and of 3, the CLI loop runs as many tool calls as the API loop, ends as `limit_reached` with `tool.loop_limit`, and records
`enforced_by_parent`.

**Acceptance Scenarios**:

1. **Given** a budget of 1 and a stand-in that sends the second tool call before it writes the line that ends the first
   turn, **When** the loop runs, **Then** exactly 1 tool call runs, the program is ended by the runner, and the result
   equals the API loop's for the same session (same text, turns, tool calls and log).
2. **Given** the same stand-in and a budget of 3, **When** the loop runs, **Then** exactly the API loop's tool calls run and
   none after the third turn.
3. **Given** the same stand-in and a session that ends within its budget, **When** the loop runs, **Then** every tool call
   runs once, in order, and the loop ends normally (nothing is held forever, nothing is cut short).
4. **Given** a call that the stream never shows, **When** the wall-clock limit ends the program, **Then** the call never ran,
   the loop is not started again by itself, and the record says `stop` `timeout` with `cli.timeout`.

---

### User Story 2 - The loop is unchanged when nothing arrives early (Priority: P2)

When the stream line arrives first (the usual order), or when Claude Code keeps its own limit, the loop behaves exactly as
before: the same tool calls, the same records.

**Why this priority**: The fix must not change any loop that was already right.

**Independent Test**: The existing tool loop tests (`test_cli_tool_loop`, the mg_real_run lane tests) pass unchanged.

**Acceptance Scenarios**:

1. **Given** a stand-in in the usual order, **When** any existing tool loop test runs, **Then** it passes unchanged.
2. **Given** `--max-turns` confirmed, **When** the loop runs, **Then** the bridge is served as before and the record says
   the limit was passed to Claude Code.

---

### Edge Cases

- A tool call that the stream never shows: held until the run's wall-clock limit; never run; the loop record says `stop` `timeout`
  (`cli.timeout`).
- A refused (unlisted) tool: it also belongs to a tool use of the stream and is held the same way; refusing it runs nothing,
  but its place in the count must not let a later call through early.
- Several tool uses in one turn: each is shown before its call; calls are served one by one in the stream's order.
- The tool list the bridge asks for at its start is not a tool call and is answered at once.
- The final turn without tools (`--resume`, MG-4116) is a second program run that offers no tools, so nothing is held there;
  `calls_held` counts the tool loop's run only.
- The program ends while a call is held: the held call is dropped unanswered; nothing is run after the end.
- A tool use that Claude Code answers itself (a tool name it does not know) never reaches the bridge: once its result is in the
  stream it no longer counts, so a later call cannot pass early.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the runner keeps the turn limit itself (`enforced_by_parent`), the runner MUST serve the n-th tool call
  (or refused tool) of the bridge only after the stream has shown at least n tool uses within the budget. The count is what the bridge saw (amendment 001, rule 1): a call is
  answered only against a tool use of the bridge read within the budget, with the same name, no result read yet and not used by
  another call. A tool use whose result the stream shows without a call having come over the bridge never opens room for one more call.
- **FR-002**: A tool call that the stream has not shown yet MUST be held: not answered and not run, while the runner goes on
  reading the stream.
- **FR-003**: A tool use that the stream shows only after the budget's last turn MUST NOT count; its tool call MUST never
  run, in any order of arrival.
- **FR-004**: A held call MUST never be served after the runner has ended the program; a call held until the run's wall-clock
  limit is never run, the loop is not started again by itself, and the loop record says `stop` `timeout` (`cli.timeout`).
- **FR-005**: When Claude Code keeps the limit itself (`--max-turns` confirmed), the bridge MUST be served as before.
- **FR-006**: The stand-in for Claude Code MUST offer a setting that sends each tool call on the bridge before it writes the
  stream lines before that call, so the bad order happens every time: it sends the call, waits for the answer for the
  setting's value in milliseconds, then writes the lines, then waits for the answer as usual. The setting is off by default.
- **FR-007**: A test MUST run the loop with that setting for a budget of 1 and of 3 and for a session within its budget, and
  compare with the API loop, and check that the record's `calls_held` is above 0; it MUST fail when the hold of FR-001 is
  taken out (one planted fault).
- **FR-008**: The loop record MUST hold `calls_held`: how many tool calls (or refused tools) were held at least once because
  they arrived on the bridge before the stream had shown them (0 when every call arrived after its line, and always 0 when
  Claude Code keeps the limit itself). In the usual order it is mostly 0, but under load a call can still arrive first and
  be held, so only the max-turns path promises 0.

### Key Entities

- **Shown tool use**: a tool use in Claude Code's stream, counted once per distinct tool use id, in stream order, within the
  budget; the count belongs to one program run.
- **Held tool call**: a call on the bridge whose shown tool use has not been read yet.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the bad order forced, the CLI loop runs the same number of tool calls as the API loop in 100% of the
  test's runs (budgets 1 and 3, and a session within its budget), and its record shows `calls_held` above 0.
- **SC-002**: With the hold taken out (planted fault), the same test fails (more tool calls run than the API loop's).
- **SC-003**: Every existing tool loop test passes unchanged.

## Assumptions

- Claude Code's print mode writes each assistant message with its tool uses into the stream before it runs those tools.
  If a version does not, its calls are held until the wall-clock limit and the loop fails safely (nothing is run past
  the limit); that is a finding for the next round, not a silent change.
- Only the bridge's tools run in a tool loop (Claude Code's own tools are off), so every tool use of the stream belongs to
  a bridge call or a refused tool.
- The tool loop runs only in mg_real_run's lanes and their tests; the studio and the factory have no tool loop on this path.
- Public page: none of the guides names how the runner keeps the turn limit, so no guide changes (checked 2026-12-23 with
  `git grep -n -i "max-turns\|enforced_by_parent\|turn budget\|loop_turn_budget" HEAD -- docs/cli docs/guides docs/mcp
  docs/architecture`: no hit; docs/cli/README.md:768 names the tool loop only for MG-4369's repeats, unchanged here). specs/4116 (the limit
  enforced by the parent) stays as it is: this feature adds the order rule and names MG-4116 as its predecessor.
