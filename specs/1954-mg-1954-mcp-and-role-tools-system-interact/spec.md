# Feature Specification: Cut-off tool arguments get their own code; tools withheld when the output budget is too small

**Feature Branch**: `feat/r7-g134-roles` (group R7-G134, slot 3)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1954 (CAP-0405 part 1; actor system, artifact MCP and role tools). AC-1: "A tool argument cut off by the
output limit gets its own code, distinct from malformed, and tools are withheld when the remaining budget is too small
to hold a call. Test ai.toolloop_truncated_code [fail: A cut-off argument is reported as malformed.]"

## Measured today (before this feature)

- The local compatible route (LM Studio or Qwen) reports a tool call whose arguments were cut at the output limit
  (`finish_reason` "length") as `response.malformed` ("tool call arguments are not valid JSON").
- The streamed Claude route reports a tool input cut at the output limit as `stream.malformed` ("tool input is not a JSON
  object").
- The tool loop reports any reply stopped at the output limit as the generic `tool.truncated`, whether or not the reply
  carried tool calls.
- The tool loop has no notion of an output budget across calls: it always offers every tool, even when the budget left
  could not hold a complete call.

## Clarifications

### Session 2026-12-22

Autonomous run (owner's standing rule: routine reversible choices take the recommended default; recorded here).

- Q: Once tools are withheld because a reply did not report usage, are they withheld for the rest of the loop? → A: Yes,
  for the rest of the loop; usage that was not reported cannot be proven later (conservative, matches the existing
  `usage.reported` rule).
- Q: What output limit does a request get when a budget is set? → A: The smaller of the request's own output limit and the
  budget left; a request whose own limit is already smaller keeps it unchanged.
- Q: What happens when the model calls a tool in reply to a request that offered no tools? → A: The existing "not offered"
  refusal (`tool.unknown`) applies, and no handler runs.
- Q: Does the final turn without tools (MG-1101) cap its output limit to the budget left as well? → A: Yes, the same cap
  applies; a used-up budget stops it before sending.
- Q: Should the new code be retried automatically by the loop or the callers? → A: No; like every limit failure it is
  reported once and nothing is resent (no automatic resend rule).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A cut-off tool argument is named as cut off, not as malformed (Priority: P1)

A person (or a studio role task, or an experiment record) runs a role task whose model starts a tool call and runs out
of output room mid-argument. The failure they see says the tool argument was cut off by the output limit, so they know to
raise the limit or shorten the task, instead of a "malformed" message that suggests a broken model or transport.

**Why this priority**: This is AC-1's named test failure ("A cut-off argument is reported as malformed").

**Independent Test**: Scripted providers (no network, no provider call) return a reply stopped at the output limit
with a cut tool call; the loop's failure code is `tool.arguments_truncated` on every route.

**Acceptance Scenarios**:

1. **Given** a compatible-route reply whose finish reason is the output limit and whose tool-call arguments do not parse,
   **When** the reply is classified, **Then** the failure code is `tool.arguments_truncated`, its kind is "limit
   exceeded", and the message names the output limit.
2. **Given** a streamed reply whose stop reason is `max_tokens` and whose tool-input block does not parse, **When** the
   stream is finished, **Then** the failure code is `tool.arguments_truncated`.
3. **Given** a reply that stopped at the output limit and carries one or more tool calls, **When** the tool loop handles
   it, **Then** the loop stops with `tool.arguments_truncated`, runs no handler of that turn, and sends nothing more.
4. **Given** a reply with unparseable tool arguments and a normal finish reason (not the output limit), **When** it is
   classified, **Then** the old code stays (`response.malformed` on the compatible route, `stream.malformed` on the
   streamed route).
5. **Given** a reply that stopped at the output limit with no tool calls, **When** the loop handles it, **Then** the old
   code `tool.truncated` stays.

---

### User Story 2 - Tools are withheld when the output budget left is too small for a call (Priority: P1)

A caller that sets an output budget for the whole loop does not want the model to start a tool call it cannot finish.
When the budget left is below the room one call needs, the next request offers no tools and asks for no more output than
the budget left; when no budget is left, nothing is sent.

**Why this priority**: AC-1's second clause ("tools are withheld when the remaining budget is too small to hold a call").

**Independent Test**: A scripted provider reports output tokens per reply; with a budget and a minimum call size set,
the request that follows a large reply carries no tools and a capped output limit, and a used-up budget sends nothing.

**Acceptance Scenarios**:

1. **Given** a budget of B output tokens and a minimum call size M, **When** the output tokens reported so far leave
   fewer than M tokens, **Then** the next request has no tools, its output limit is the smaller of its own and the budget left, the loop log
   gets one "tools withheld" event, and the result says tools were withheld.
2. **Given** the same settings, **When** the budget left is M or more, **Then** the request offers every tool unchanged.
3. **Given** the output tokens reported so far reach or pass B, **When** the loop would send again, **Then** it stops
   with `tool.budget_exhausted` before sending, and the provider is not called.
4. **Given** no budget set (the default), **When** any existing route runs, **Then** its requests and results are byte
   for byte what they were before this feature.
5. **Given** a reply that did not report usage, **When** a budget is set, **Then** the loop cannot prove the budget left
   and withholds tools from the next request (the conservative choice), with its output limit capped to the budget left
   assumed from the reports it has.

---

### User Story 3 - Records count a cut-off argument as truncated (Priority: P2)

A full-song record or a role-task record that failed on `tool.arguments_truncated` is filed in the same "truncated" class
as other output-limit cuts, so counts and reports do not grow a new unknown class.

**Independent Test**: The record classifier maps `tool.arguments_truncated` to "truncated".

**Acceptance Scenarios**:

1. **Given** a window report whose error code is `tool.arguments_truncated`, **When** it is classified, **Then** its class
   is "truncated".

### Edge Cases

- A reply at the output limit whose tool arguments do parse (the model closed the JSON just in time) still stopped at the
  limit with tool calls: the loop reports `tool.arguments_truncated` and runs nothing, because a call made at the limit
  may be incomplete in meaning even when it parses.
- A context-window stop (`model_context_window_exceeded`) is treated like the output limit for this rule.
- A minimum call size of 0 with a budget set never withholds tools; only a used-up budget stops the loop.
- The budget check also applies to the final turn without tools (MG-1101): a used-up budget stops it with
  `tool.budget_exhausted` and the final-turn outcome is "not sent".
- A saved (replayed) answer counts its reported output tokens toward the budget like a sent one.
- Stored records and saved journals that hold the old codes replay unchanged; nothing rewrites them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST have one failure code `tool.arguments_truncated`, of kind "limit exceeded", meaning "a tool
  argument was cut off by the output limit".
- **FR-002**: One shared classifier MUST decide the code for a tool argument that does not parse: the output limit (or the
  context window) as the stop reason gives `tool.arguments_truncated`; any other stop reason gives the caller's existing
  malformed code. The compatible route and the streamed route MUST both use it. It MUST not link Qt.
- **FR-003**: The tool loop MUST stop with `tool.arguments_truncated` when a reply stopped at the output limit or the
  context window carries tool calls, and MUST run no handler of that turn. A reply at those limits with no tool calls
  keeps `tool.truncated`.
- **FR-004**: The tool loop MUST accept an optional output budget (in output tokens, 0 = off, the default) and a minimum
  call size (in output tokens). Before each send it computes the budget left as the budget minus the output tokens
  reported so far.
- **FR-005**: When the budget left is above 0 and below the minimum call size, or when an earlier reply did not report
  usage (from then on, for the rest of the loop), the next request MUST carry no tools; the loop log MUST get one event
  noting "tools withheld" with the budget left for each such request, and the result MUST carry a "tools withheld" flag.
  A tool call in reply to such a request MUST be refused as not offered (`tool.unknown`), with no handler run.
- **FR-005a**: With a budget set, every request (the final turn without tools included) MUST have an output limit no
  larger than the budget left; a request whose own limit is smaller keeps it.
- **FR-005b**: Neither new code is retried or resent automatically.
- **FR-006**: When the budget left is 0 or below, the loop MUST stop with `tool.budget_exhausted` before calling the
  provider or the journal's send hook.
- **FR-007**: With no budget set, every request, result, event log and failure of every existing route MUST stay byte for
  byte as before, except the code change of FR-002/FR-003 for replies stopped at the output limit with tool calls or cut
  arguments.
- **FR-008**: The record classifiers that file `tool.truncated` as "truncated" MUST file `tool.arguments_truncated` the
  same way: the full-song record class ("truncated") and the role task's truncated fallback code.
- **FR-009**: The test `ai.toolloop_truncated_code` MUST cover FR-001..FR-008 with scripted providers and fixed
  transport bytes only (no network, no provider call, no spend), and MUST include a planted run in which the classifier
  is reverted to the malformed code; the planted run MUST be reported as caught.

### Key Entities

- **Failure code `tool.arguments_truncated`**: kind limit exceeded; message names the output limit and the tool when known.
- **Failure code `tool.budget_exhausted`**: kind limit exceeded; nothing was sent.
- **Output budget settings**: budget (tokens, 0 = off) and minimum call size (tokens).
- **Tools-withheld event**: a loop log entry with the iteration and the budget left (numbers only, no prompt or reply
  content); and a result flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test, 100% of the cut-argument cases on the compatible, streamed and loop routes report
  `tool.arguments_truncated`, and 0 of them report a malformed code.
- **SC-002**: 100% of the unparseable-argument cases without an output-limit stop keep their old malformed code.
- **SC-003**: With a budget set, every request whose budget left is below the minimum call size carries 0 tools, and a
  used-up budget makes 0 provider calls.
- **SC-004**: The existing tool-loop, final-turn, tool-safety and role tests pass unchanged (0 golden files changed).
- **SC-005**: The planted classifier revert is caught (the check fails on it) in 1 of 1 planted runs.

## Assumptions

- "Output limit" means the provider's documented output-token stop (`max_tokens` for Claude, `length` for compatible
  servers) and the context-window stop; both already map to the "max tokens" and "context window" stop reasons.
- Usage reports count output tokens; the budget is counted in those, not characters.
- No caller sets the budget in this feature; it is an option for role tasks and experiments to use later, so all
  current routes stay as they are (FR-007).
- The Qt route's change is limited to calling the shared classifier at its one parse site; no other Qt code changes.
- No MCP tool, CLI command or schema literal is added; the tool catalogue is unchanged.
