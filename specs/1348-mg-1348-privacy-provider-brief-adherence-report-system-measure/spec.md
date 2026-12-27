# Feature Specification: MG-1348 Role-limit worst case and the upper-bound line for a role-call price

**Feature Branch**: `feat/spec-ahead-3` (spec directory `1348-mg-1348-privacy-provider-brief-adherence-report-system-measure`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "Privacy/provider: brief adherence report, system: measure (CAP-0062, R-IDEA-43742; merged into
CAP-0033 but kept). AC-1: price role call real limit dry run: worst case uses role limits; upper bound kept. Test
backlog.cap_0062.ac01_price_role_call_real_limit_dry_run [fail: Worst case dropping the upper bound line]. Nearest
MG-488, MG-660, MG-1080."

**Depends on**: MG-1319 (the per-call `price` block of `studio role run --dry-run`). Built on the same branch, after it.

**Context**: MG-1319 prices one provider call. A role run may make up to `max_turns` + 1 provider calls (max turns 2..8, default 4; the last is the turn without tools),
each with the role's maximum output. The system must state the worst case of the whole run from those role limits, and
must state plainly which parts are a true upper bound (output tokens, and the cost of output) and which are only an
estimate (input tokens of later turns grow with tool results). The "upper-bound line" is that statement; it is always
present, so nobody reads an estimate as a ceiling.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: How many provider calls can a role run make at most? → A: max turns + 1: studio role runs set the tool loop's final
  turn without tools (one more call after the last tool turn; plan.md names the place), so the worst case counts
  `calls = max_turns + 1`; dropping that extra call would understate the bound.
- Q: Does the final no-tool turn's input estimate differ from the first call's? → A: It carries no tool definitions, so
  its estimate is no larger than the first call's; the worst case uses the first call's estimate for every call, which
  stays labelled an estimate in the upper-bound line.
- Q: What is the exact upper-bound sentence? → A: "Upper bound: output tokens and the output part of the cost (calls x
  maximum output). Estimate only: input tokens and the input part of the cost; later turns add tool results."

### Session 2026-12-23

Independent reader's repair (reader acc0, 2026-12-23), recorded as the answer of this autonomous run.

- Q: What acceptance scenario does User Story 2 test? → A: Given a dry run with no session and no prices, When it is
  made in JSON and in text, Then both carry the upper-bound sentence above.

### Session 2026-12-25

Checklist repair (requirements review of 2026-12-25, gate 6), wording only; reversible lead decisions, no one asked.

- Q: How is the "max turns + 1" rule said without the code place? → A: In plain words (one more call without tools after
  the last tool turn); the header file and its lines stay in plan.md. No requirement changes.
- Q: Where does the 256 of User Story 1's Independent Test come from? → A: It is the role run's maximum output per call,
  the studio's default when no other maximum is set (as built at c4f3744e99).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Worst case of the whole role run (Priority: P1)

The dry-run price block gains a `worst_case` part computed from the role limits: calls = `max_turns` + 1 (the final turn
without tools), output tokens = calls x the role's maximum output, input tokens = calls x the first call's input estimate (labelled an
estimate), and the cost of those numbers at the given prices; plus, with a session, whether the session's remaining
limits cover that worst case.

**Why this priority**: AC-1 ("worst case uses role limits").

**Independent Test**: With `--max-turns 3` and planted prices, the worst case reports 4 calls, 4 x 256 output tokens (256 is the role run's maximum output per call, the studio's default),
4 x the per-call input estimate, and the matching cost; with `--max-turns 5` the numbers scale to 6 calls.

**Acceptance Scenarios**:

1. **Given** max turns 3, **When** the dry run is made, **Then** the worst case shows 4 calls and output 1024 tokens.
2. **Given** a session whose remaining output limit is 500 tokens, **When** the dry run is made, **Then**
   `covered: false` names the dimension, and the per-call admission of MG-1319 is unchanged.

---

### User Story 2 - The upper-bound line is always kept (Priority: P1)

The worst case carries an `upper_bound` line: one sentence that the output tokens and the output part of the cost are a
true upper bound, and that input tokens and the input part of the cost are an estimate (a character heuristic, and later
turns add tool results). It is present whether or not a session or prices are given, and also in the text output.

**Why this priority**: AC-1 ("upper bound kept"); the planted fault removes it.

**Independent Test**: The line is present in the JSON and in the text for every case (session or not, prices or not);
the planted fault that drops it fails the test.

**Acceptance Scenarios**:

1. **Given** a dry run with no session and no prices, **When** it is made in JSON and in text, **Then** both carry the
   upper-bound sentence of the Clarifications (and the cost is 0 USD).

### Edge Cases

- No prices: cost is 0 USD and the line still appears.
- Max turns outside 2..8: refused as today (`studio.usage.max_turns`).
- No session: `covered: null`.
- Nothing is sent, reserved or staged (MG-1319 FR-004 holds).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The dry-run price MUST add `worst_case` with `calls` (= max turns + 1, the final turn without tools), `output_tokens` (= calls x the role
  request's maximum output), `input_tokens` (= calls x the per-call input estimate) and `cost_usd` (from those tokens at
  the given prices).
- **FR-002**: `worst_case` MUST add `upper_bound`, the fixed sentence of the Clarifications (output tokens and output
  cost are an upper bound; input tokens and input cost are an estimate); it MUST always be present, including the text output.
- **FR-003**: With a session, `worst_case.covered` MUST be true when every limited dimension's remaining amount covers
  the worst case, else false with `dimension`; it is advice and never changes the per-call admission of MG-1319.
- **FR-004**: The worst case MUST use the role run's limits as given on the command (`--max-turns`, the role request's
  maximum output), never hidden defaults that differ from the real run.
- **FR-005**: Offline and mock only; no provider call or spend in tests; mocks never count as real models; no consent
  change; no metric or registry row (decision 325).
- **FR-006**: Test `backlog.cap_0062.ac01_price_role_call_real_limit_dry_run` MUST cover US1 and US2 and MUST fail for the
  planted fault (the worst case without the upper-bound line).

### Key Entities

- **Worst case**: calls, output tokens, input tokens, cost, covered, dimension, upper-bound line.

## Success Criteria *(mandatory)*

- **SC-001**: The worst-case numbers match the hand-computed values for max turns 2, 3 and 8 (3, 4 and 9 calls; 100%).
- **SC-002**: The upper-bound line is present in 100% of dry-run answers; the planted fault fails.
- **SC-003**: 0 requests sent in every case.

## Assumptions

- "Role limits" means the run's max turns and the role request's maximum output, the limits a real run obeys.
- Size: about 1-1.5 hours on top of MG-1319; no split.
