# Feature Specification: Honest output and input limits on every role request (MG-1374)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1374-mg-1374-privacy-provider-spend-ledger-system-create`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1374 (CAP-0088; units R-IDEA-8032, R-IDEA-43500, R-IDEA-43910, R-IDEA-44027, R-IDEA-6135; actor system,
artifact spend ledger), started under owner decisions 311 and 323. The ledger acceptance text has no AC numbers; read as
three acceptance criteria: AC-1 "Mock role with capped 400-token partial tool input; inspect raw stop reason, invalid
incomplete call, dispatch count and no applied edit. Plant parser treating partial object as successful tool action."
AC-2 "Set per-role limits with complete expected arguments; inspect every outgoing request and receipt. Plant hidden 400
maximum across differently configured roles." AC-3 "Compare estimated vs reported input on Unicode/tool-heavy held
fixtures. Require conservative upper bound or refuse when uncertain. Plant an underestimation on a long tool
declaration."

## Measured today (before this feature)

- The tool loop already refuses to run a tool call from a reply that stopped at the output limit
  (`tool.arguments_truncated`, MG-1954, test `ai.toolloop_truncated_code`), and a role records the raw stop reason and the
  number of cut-off answers in its provenance (MG-1141, `truncated_responses`, `stop_reason_raw`). No single check yet
  proves, on the role path, all four facts of AC-1 together (raw stop reason kept, call reported invalid, exactly one
  dispatch, song unchanged and no proposal staged).
- A person can set a per-role output limit (256..32768 tokens per request, MG-483 role configuration). Three specialist
  steps then silently send less: two commentary steps cap the request at 400 tokens and the melody hook step at 600,
  whatever the role's configured limit. Nothing in the request record or the spend-ledger receipt says the configured
  limit was overridden.
- The input-token estimate used before sending (half the byte count plus 16 per turn) is labelled an estimate, not a
  bound; on the recorded MG-286 run the provider reported up to about 20 % more input than estimated
  (`core.budget_estimate_vs_recorded`). Under an input or cost cap the admission check still uses this estimate, so a
  request with many tool declarations or much non-Latin text can be admitted below the cap and then cost more.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How large is the fixed allowance for the provider's tool-use preamble in the conservative bound? → A: A named
  constant of 600 tokens per request whenever at least one tool is offered (above the provider's published tool-use
  system-prompt counts of a few hundred tokens); the implementer confirms the published figure from the official
  documentation, with no provider call, and records the source in research.md.
- Q: Which content can the bound not measure? → A: Any content block whose type is not text, tool call, tool result or
  thinking passed back unchanged (for example an image or a document block); such a request is refused under an input
  or cost cap with `budget.input_bound_unknown`.
- Q: Is plain ASCII prose also counted at one token per byte? → A: No; ASCII prose (system prompt, turn text) keeps the
  heuristic estimate raised by the documented tolerance (x 1.25, rounded up); tool declarations, output schemas, tool
  inputs, tool results, thinking blocks and every non-ASCII byte count one token per byte.
- Q: Which held fixtures does the comparison use? → A: The committed MG-286 recorded requests with their reported input
  counts (tests/fixtures/r6/spend_safety/mg286), plus committed synthetic Unicode and tool-heavy requests whose
  reference is the byte-level worst case (labelled synthetic, not a provider count). Recording new reported counts is
  owner/operator-run.
- Q: Where is the source of each sent output limit recorded? → A: In the role's provenance record as an optional
  per-request list (written only when set, so earlier records are unchanged), and the ledger attempt keeps the reserved
  output tokens as today; no new ledger column.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A cut-off tool call never changes the song (Priority: P1)

A role task runs with an output limit that is too small for its tool call. The model's reply stops at the limit in the
middle of a tool call. The person sees that the call was cut off by the output limit, the song is unchanged, no proposal
was staged, and the request was sent once only.

**Why this priority**: AC-1; a parser that treated the partial call as complete could stage an edit the model never
finished, and a retry would spend twice.

**Independent Test**: a mock provider (no network, 0 USD) answers a role's first request with a reply stopped at the
output limit whose tool input is a partial object; the role's record, the ledger attempt and the workspace are inspected.

**Acceptance Scenarios**:

1. **Given** a role whose request carries an output limit of 400 tokens and a mock reply stopped at `max_tokens` with a
   partial tool input, **When** the role task runs, **Then** the role's record keeps the raw stop reason `max_tokens`,
   the failure is `tool.arguments_truncated`, the spend ledger has exactly one dispatched attempt, and the workspace head
   and staged proposals are unchanged.
2. **Given** the same reply where the partial tool input happens to parse as a JSON object, **When** the role task runs,
   **Then** the result is the same (a call made at the limit is never run, even when it parses).
3. **Given** a planted parser that accepts the partial object as a finished tool call, **When** the check runs against
   it, **Then** the check fails (the planted fault is caught).

---

### User Story 2 - The configured per-role limit is the one that is sent (Priority: P1)

A person sets different output limits for different roles (for example 1024 for one, 4096 for another, 8192 for a
third). Every request each role sends carries exactly that role's configured limit, lowered only by the provider's own
declared maximum, and the spend-ledger receipt reserves that same number. When a step does lower the limit, the record
says why.

**Why this priority**: AC-2; a hidden constant cuts tool arguments short (causing User Story 1 failures) and makes the
person's setting meaningless.

**Independent Test**: three roles with different configured limits run against a mock provider that records every
request; each request's output limit and each ledger attempt's reserved output tokens are compared with the
configuration.

**Acceptance Scenarios**:

1. **Given** roles configured with output limits of 1024, 4096 and 8192, **When** each runs its single-request and
   tool-loop steps against a recording mock provider, **Then** every outgoing request of a role carries that role's
   limit and every ledger attempt reserves the same output tokens.
2. **Given** a provider that declares a lower maximum output (for example 2048), **When** the 4096 and 8192 roles run,
   **Then** their requests carry 2048 and the record names the provider maximum as the reason.
3. **Given** a role with no configured limit (role default), **When** a step with its own short default runs, **Then**
   the step default is sent as today and recorded as the step default.
4. **Given** a planted fixed 400 maximum applied to every role, **When** the check runs against it, **Then** the check
   fails.

---

### User Story 3 - The input bound admitted under a cap is really a bound (Priority: P2)

Under an input-token or cost cap, the admission check reserves a conservative upper bound of the input, so the
provider's reported input never exceeds what was reserved on the held fixtures, including requests heavy in tool
declarations and non-Latin text. When the bound cannot be made, the request is refused before anything is sent.

**Why this priority**: AC-3; an under-estimate lets a request pass a cap and then overspend.

**Independent Test**: committed fixtures with provider-reported input counts (held records, no new call) are compared
with the bound; a planted estimator that undercounts a long tool declaration must be caught.

**Acceptance Scenarios**:

1. **Given** every held fixture request with its reference input count (provider-reported for the MG-286 records,
   byte-level worst case for the synthetic ones), **When** the conservative bound is computed, **Then** the bound is at
   least the reference for every request, and the comparison report lists each request's estimate, bound and
   reference, labelled reported or synthetic.
2. **Given** a request with a long tool declaration and mostly non-Latin text, **When** the bound is computed, **Then** it
   is at least the request's byte-based worst case for those parts.
3. **Given** a request carrying content the bound cannot measure, **When** it is admitted under an input or cost cap,
   **Then** it is refused before sending with `budget.input_bound_unknown`, nothing is reserved, sent or retried.
4. **Given** a planted estimator that undercounts a long tool declaration, **When** the check runs against it, **Then**
   the check fails.
5. **Given** no input or cost cap, **When** a request is admitted, **Then** admission is unchanged (old route).

### Edge Cases

- Reply stopped at the context-window limit instead of `max_tokens`: treated like the output limit (MG-1954 rule).
- A cut-off reply with text and no tool call: `tool.truncated`, nothing applied, one dispatch.
- Usage not reported on the cut-off reply: the ledger attempt is charged at its reservation (MG-485 rule), never zero.
- Configured limit above the provider's declared maximum: the provider maximum is sent and recorded.
- Role tool-loop output budget smaller than the configured per-request limit: the remaining budget is sent (MG-1954),
  recorded as the budget left.
- Older workspaces and role records without the new limit-source field read as "not recorded" (old route).
- A held fixture without a reported input count is skipped and listed, never treated as zero.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A role reply stopped at the output or context limit that contains any tool call MUST NOT run, stage or
  apply that call, whether or not its input parses; the role's failure is `tool.arguments_truncated`.
- **FR-002**: The role's record MUST keep the raw stop reason of that reply and count it as a cut-off answer.
- **FR-003**: A cut-off reply MUST produce exactly one dispatched spend-ledger attempt; nothing is resent, retried or
  switched to another provider or key automatically.
- **FR-004**: When a role has a person-configured output limit, every request of that role (single request and every
  tool-loop turn) MUST carry that limit, lowered only by the provider's declared maximum or the remaining tool-loop
  output budget; no step may apply a fixed smaller constant.
- **FR-005**: When a role has no configured limit, a step MAY use its own documented default; the record says so.
- **FR-006**: The role's provenance record MUST name, per request, the output limit sent and its source: configured,
  step default, provider maximum or budget left, in an optional list written only when set. Older records without the
  field stay valid and read as "not recorded".
- **FR-007**: The spend-ledger reservation of every role request MUST reserve exactly the output limit that request
  carries.
- **FR-008**: Under an input-token or cost cap, admission MUST reserve a conservative input upper bound, not the
  heuristic estimate; the heuristic estimate stays shown, labelled as an estimate.
- **FR-009**: The conservative bound MUST count tool declarations, output schemas, tool inputs, tool results, thinking
  blocks and every non-ASCII byte at one token per byte, ASCII prose at the heuristic estimate x 1.25 (rounded up), 16 tokens per turn plus
  one preamble turn as in the estimate, and 600 tokens per request when any tool is offered; it is never lower than the heuristic estimate.
- **FR-010**: A request carrying a content block other than text, tool call, tool result or thinking MUST be refused
  before sending under an input or cost cap with `budget.input_bound_unknown` (in-memory session budget) or
  `ws.budget.input_bound_unknown` (workspace spend ledger); nothing is reserved or sent.
- **FR-011**: A check MUST compare, for every held fixture request (the committed MG-286 recorded requests, and the
  committed synthetic Unicode and tool-heavy requests against their byte-level reference), the estimate, the bound and
  the reference count, and fail when any reference exceeds the bound.
- **FR-012**: Without an input or cost cap, admission and the estimate stay exactly as before (old route).
- **FR-013**: Every check uses mock or replay providers and committed fixtures only: zero outbound connections, no
  credentials read or logged, mocks never counted as real models.

### Key Entities

- **Sent output limit record**: per role request, the output limit sent and its source.
- **Conservative input bound**: the input tokens reserved under a cap; never lower than the estimate.
- **Held fixture**: a committed request description with a reference input count: either the provider-reported count
  from an earlier recorded run (the MG-286 records, labelled reported) or the byte-level worst case of a synthetic
  Unicode or tool-heavy request (labelled synthetic). No new provider call is made to create or use it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the cut-off check, 0 tool calls are run or staged, the song is byte-identical before and after, and the
  ledger holds exactly 1 dispatched attempt.
- **SC-002**: For 3 roles with 3 different configured limits, 100 % of outgoing requests and ledger receipts carry the
  configured limit (or the recorded lower provider maximum).
- **SC-003**: On every held fixture request with a reported count, the bound is at least the reported input (0
  exceedances); the report lists the largest margin.
- **SC-004**: Each of the three planted faults (partial call accepted, hidden 400 maximum, undercounted tool declaration)
  makes its check fail.
- **SC-005**: The checks contact no provider and spend 0 USD.

## Assumptions

- Agent-doable scope only: tooling, core rules and planted or replayed checks. Recording new provider-reported counts
  for further Unicode or tool-heavy fixtures needs a live call and is owner/operator-run, never done by an agent; this
  feature uses only fixtures already committed or built from committed recorded counts.
- Reservation before send, no automatic resend and no silent provider or key switch hold unchanged.
- The specialist steps' short defaults stay for roles without a configured limit.
- Covers role requests in the studio and orchestration paths through the shared role request path; experiment drivers
  that build requests on their own are out of scope.
