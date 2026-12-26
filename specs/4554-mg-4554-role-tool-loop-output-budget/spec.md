# Feature Specification: A role's tool loop starts no tool round it cannot afford

**Feature Branch**: `spec/t1-parts` (part M, MG-4554)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4554 (MONEY). Ledger AC-1: with too little budget left no tool round is started.

## Words

- **Tool round**: one request to the model that offers the role's tools, so the model may answer with tool calls instead of the role's answer.
- **Loop output budget**: the output tokens a role's whole tool loop may use (the role budget's loop limit; 0 = the per-request allowance times the turns left).
- **Turn allowance**: the output tokens one request of the role may use (after the provider's own cap).

**The gap in this version** (read in the code at e38055a034, not reproduced; code places in plan.md, "Code places"):

- When a role uses tools, the studio works out the tokens its loop may still use, but only refuses a request when nothing is left (`budget.tokens`) and
  otherwise shortens the request to what is left, still offering the tools.
- So with, say, 40 tokens left a tool round is sent: the model starts a tool call, is cut off (counted as truncated), the tokens are paid and the role ends
  with no answer.
- The tool loop already has a rule for this (MG-1954): below a minimum it sends the request without tools. Nothing in the product turns that rule on.

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: How many tokens must be left for a tool round? → A: The role's turn allowance (its per-request output tokens after the provider's cap): a tool round may not be cut shorter than one normal turn. No new setting.
- Q: Which code does the person see when the budget is used up? → A: `budget.tokens`, as today: the role maps the loop's `tool.budget_exhausted` to it, so words, records and the existing row stay the same.
- Q: Does a request sent without tools still ask for the role's answer schema? → A: Yes; it is the same request with the tools removed, so the answer is parsed as any role answer.
- Q: Is the minimum also applied to the final turn without tools (MG-1101)? → A: That turn has no tools; only its output allowance is cut to what is left, as MG-1954 does.
- Q: Does this change the paid factory or the CLI route? → A: The factory and the Claude Code route are not changed. The studio's role sends with tools are, by
  design, and through the Claude API they are paid: that is the point of the feature (a cut-off tool round is paid for).
- Q: What about providers whose replies report no usage (for example a local server without usage fields)? → A: Their loops keep their tools as today. MG-1954's
  rule would withhold tools after any reply without usage, whatever budget is left; the role path turns that part off, so only a known shortfall withholds tools.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Too little left: the role answers without tools (Priority: P1)

**Why this priority**: a cut-off tool round is paid for and yields nothing.

**Independent Test**: core, scripted provider: a role with a loop budget smaller than one turn allowance: the first request offers no tools; the role's
answer comes from it; one request sent.

**Acceptance Scenarios**:

1. **Given** a loop budget left below the turn allowance, **When** the role's next request would be sent, **Then** it is sent without tools (one "tools
   withheld" note in the role's record) and its output allowance is the budget left.
2. **Given** nothing left, **Then** nothing is sent and the role fails with `budget.tokens` as today.
3. **Given** a reply that reported no usage, **Then** later requests of that loop keep their tools and are shortened to what is left as today (FR-005).

### User Story 2 - Enough left: unchanged (Priority: P1)

**Independent Test**: the existing `core.role_tool_use` rows pass unchanged; a loop budget of several turns runs its tool rounds as today.

**Acceptance Scenarios**:

1. **Given** a loop budget left of at least one turn allowance on every turn, **When** the role runs its tool rounds, **Then** every request offers the tools and
   is byte for byte the request of today.
2. **Given** a provider whose replies report no usage and an ample budget, **When** the role runs, **Then** every request offers the tools, as today.

### User paths (B13.6)

```
PATH      binary: mg_core_tests role_tool_use_check (core.role_tool_use), new rows with the scripted provider
INPUT     loop budget 40 tokens, turn allowance 1024; then a budget that runs out after the first tool round
SEES      the role's answer from a request without tools; record notes "tools withheld"; truncated count 0
STORED    the role's provenance: calls 1 (or 2), toolCalls as executed, usage summed
KILL      not applicable (in-memory role call); the durable loop's resume has no test yet (Edge Cases)
NOT       a loop budget of 4 turns: tools offered on every turn (today's rows)
TEST      core.role_tool_use, gate tier (core)
```
```
PATH      window: studio (offscreen) > composer session with the scripted remote (MockRemote in test_composer_session) and a session budget below one turn
INPUT     the session's remaining output tokens below the role's turn allowance
SEES      the session shows the role's answer; no "cut off" note
STORED    the session's records show the request without tools
KILL      close at the answer: the record is on disk (MG-494 journal) and reopening does not resend
NOT       an ample budget: tools offered
TEST      backlog.mg_4554.ac01 (test_composer_session roleWithLittleBudgetAnswersWithoutTools, new), gate tier, offscreen
```

### Edge Cases

- The durable tool loop (a role loop kept on disk) on resume: the budget counts replayed turns, as today. No test covers this case yet; it is named in the
  plan.
- A provider without tool use: no change (no tool path).
- The final turn without tools (MG-1101) is also capped to what is left.
- The study arms of the MCP studio roles and the tool-safety probes keep their own loop settings (out of scope).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a role uses tools, its loop MUST know the output tokens it may still use (the same figure that refuses a request when nothing is left) and a
  minimum per tool round.
- **FR-002**: When the tokens left are below that minimum, the request MUST be sent without tools and its output allowance cut to the tokens left.
- **FR-003**: When nothing is left, nothing MUST be sent and the role MUST fail with `budget.tokens` as today.
- **FR-004**: The role's record MUST note that tools were withheld.
- **FR-005**: With enough budget, the requests MUST be byte for byte as today. A reply without reported usage MUST NOT withhold the tools by itself: such loops
  (providers that report no usage) keep their tools and today's shortening.
- **FR-007**: The tool-round minimum MUST be the role's turn allowance; `tool.budget_exhausted` MUST be shown as `budget.tokens`; the request without tools MUST keep the answer schema.
- **FR-006**: No resend, no switch of provider, no change of caps.
- **FR-008**: The AI guide's "Budgets" note (docs/guides/ai-composer.md:964-968) MUST gain one sentence: when a role's tokens left are below one turn, its
  request is sent without tools, so no tool round is cut off and paid for.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-002, FR-004 | `core.role_tool_use` new rows (tests/core_standalone/role_tool_use_check.cpp), core | options not set (today): tools offered with 40 left |
| FR-003 | the existing budget-exhausted row of `core.role_tool_use` (`budget.tokens`, 1 call) | the loop's own code shown instead |
| FR-005 | the existing rows unchanged; new row: replies without usage and an ample budget keep the tools on every turn | minimum set above the turn allowance; tools withheld after a reply without usage |
| FR-002 | `backlog.mg_4554.ac01` (test_composer_session, new), offscreen | tools offered with less than one turn left |
| FR-006 | `core.role_tool_use` new rows: one request per turn, no second request after a withheld round; the scripted provider's caps unchanged | a resend of the withheld request with tools |
| FR-007 | `core.role_tool_use` new rows: minimum equals the turn allowance; `budget.tokens` shown; the request without tools keeps the answer schema | the loop's `tool.budget_exhausted` shown; the schema dropped |
| FR-008 | `docs.mg_4554_budget_text` (new, CI docs): the sentence in docs/guides/ai-composer.md | page unchanged |
| SC-001 | `core.role_tool_use` (40 left, 1024 allowance) | as FR-002 |
| SC-002 | `core.role_tool_use` existing rows; the budget-exhausted row's fixture budget 5 -> 400 tokens (lead ruling), its assertions unchanged | as FR-005 |

### Key Entities

- **Tool-round minimum**: the output tokens a tool round needs at least.

## Success Criteria *(mandatory)*

- **SC-001**: With 40 tokens left and a 1024 turn allowance, 0 requests offer tools and 0 replies are cut off (test `core.role_tool_use`).
- **SC-002**: Every existing `core.role_tool_use` row passes unchanged, except one fixture: the row where the loop refuses a turn once its output tokens are
  spent (`budget.tokens`, 1 call) gets a loop budget of 400 tokens (one turn allowance) instead of 5, because a 5-token budget is exactly the case this
  feature changes (its first request would now go without tools). That row's assertions are unchanged (lead ruling, 2026-12-24). Test `core.role_tool_use`.

## Assumptions

- MG-1954's rule withholds tools also after any reply without usage, and today it has no switch for that. The plan therefore adds one option to the tool loop
  (default as today, so every other caller keeps MG-1954 unchanged). For the role path only, this changes MG-1954's behaviour: a reply without usage no
  longer withholds the tools; only tokens left below one turn do.
- Same place, other ids: MG-611, MG-1954, MG-1101, MG-1141, MG-832, MG-4535, MG-4558 (part M).
- Promise texts for converge (A8): the sentence of FR-008 in the AI guide's "Budgets" note (docs/guides/ai-composer.md:964-968); tests `docs.mg_4554_budget_text`
  and `core.role_tool_use`.
