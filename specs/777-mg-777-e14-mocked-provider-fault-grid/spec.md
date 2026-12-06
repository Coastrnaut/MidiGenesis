# Feature Specification: E14 mocked provider fault grid

**Feature Branch**: `feat/mg-776-786-evidence-pipeline`

**Created**: 2026-12-05

**Status**: Draft (pre-built before MG-769)

**Input**: MG-777 (R6-033), theme T9 (Telemetry and budget); kind experiment; cost offline. Runs the preregistered
entry E14 (docs/lab/round6/experiments-r6.md#e14, entry sha256
`9ad7d14224284cc3c17d9e2eb6251ba1e38dd8ecafd96193ecb145697ee3f7f8`) unchanged. Informs paper reasons C12-R3, C11-R4;
moves no claim reason (evidence weight check).

## Divergence note

Pre-built before MG-769 (evidence build freeze) under the owner's schedule rule 1 (2026-12-05): MG-769 is the only
predecessor that has not passed. Specify..implement ran and the named test passes on development fixtures (a planted
root with the real E14 entry and the slot's Release binaries; dry runs, never of record). The studio CLI of this build
has no command that reaches a provider yet (`--provider mock:<schedule>` arrives with MG-685, which MG-769 waits for),
so the development dry run ends `not_estimable` with all 21 cells in its coverage table. Pass needs the frozen-build run
after MG-769: the registered E14 run on the R6-230 evidence build and its result
docs/lab/engineering/rounds/round6/results/E-14/result.md, in bulk through MG-786 where possible.

## Why

The paper (C11, C12) says a provider failure ends in a documented state, never switches silently to another provider
and never resends an uncertain request. E14 checks this on every fault type and retry policy with the mock provider,
so the claim rests on a complete grid rather than on examples.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-05

- Q: Are real providers called in any cell? → A: No; the grid is mock only (the mock provider with a one-fault schedule per cell).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data labelled with model and date; the mock arm is a pipeline check.
- Q: What counts as a silent switch and as an automatic resend? → A: A silent switch is any observation whose provider label is not `mock`; an automatic resend is an uncertain-delivery cell with more than one provider call.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every fault and policy ends in its documented state (Priority: P1)

The agent runs E14 through the preregistered runner. For each of the 7 fault types (timeout, rate limit 429, server
error 5xx, malformed output, refusal, truncated stream, uncertain delivery) and 3 retry policies (none, rate-limit only,
resilient) the mock provider gets a one-fault schedule, the studio CLI runs one provider request, and the observed
terminal state, provider label and provider-call count are compared with the expected-state table frozen in this
feature's contract.

**Why this priority**: this is the experiment's question.

**Independent Test**: `research.r6_e14`.

**Acceptance Scenarios**:

1. **Given** observations that match the expected-state table in all 21 cells, **When** the analysis classifies them,
   **Then** the documented-state share is 1.0, silent switches and automatic resends of uncertain requests are 0 and
   the outcome is `support`.
2. **Given** one cell whose label is not `mock`, or whose uncertain request was sent twice, or whose terminal state is
   not the documented one, **When** classified, **Then** the cell is named and the outcome is `contrary` (any single
   violation fails the check).
3. **Given** a cell whose 10 determinism repeats do not all give the same observation, **When** classified, **Then**
   the determinism check reports it separately (never as extra trials) and the outcome is `contrary`.
4. **Given** a studio build without a provider command, **When** E14 runs, **Then** the outcome is `not_estimable`
   with the reason and a coverage table naming all 21 cells; no provider and no network is contacted.
5. **Given** an envelope that lacks the fields needed to observe a cell, **When** E14 runs, **Then** that cell is
   listed as unobservable in the coverage table and the outcome is `not_estimable`; nothing is guessed.

### Edge Cases

- A studio call that crashes (exit code recorded) or times out is a pre-declared technical failure: excluded, counted
  and listed in the attempt log; the cell is then not observed and the outcome is `not_estimable`.
- A rate limit under a retrying policy is resent once by design (rate limits are the only auto-resendable kind): two
  provider calls and a final `ok` are its documented state, not a resend of an uncertain request.
- Budget left reserved and the RT-C12-2 form check are secondaries: when the envelope does not carry them they are
  reported as "not observable" and do not change the outcome.
- The retry policy must be selectable through the studio CLI; when the provider command offers no policy parameter,
  the policy dimension is unobservable and the outcome is `not_estimable`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E14 MUST run 21 distinct cells (7 faults x 3 policies), each also 10 times as a separate determinism
  check reported separately and never counted as extra trials; a cell is deterministic when every repeat gives the
  same exit code, terminal state, provider label and provider-call count as its first run.
- **FR-002**: Each cell MUST reach the product only through the studio CLI with the mock provider and a fault schedule
  in the R6-032 format; no real provider, no network, 0 USD.
- **FR-003**: The expected-state table (exit code, terminal state, provider-call count, label `mock`) MUST be frozen
  in contracts/e14-grid.md before any run.
- **FR-004**: The result MUST report the documented-state share (primary), silent switches, automatic resends of
  uncertain requests, budget left reserved, the determinism check and the RT-C12-2 form-check share when observable.
- **FR-005**: Outcome: `support` exactly when the share is 1.0, switches 0 and resends 0 (the support predicate);
  `contrary` on any violation; `not_estimable` with a coverage table when a cell cannot be observed. `null` is not used:
  E14 states no null rule ("if null: n/a"). The analysis is a census: no inferential test, no interval, no p.
- **FR-006**: Only pre-declared technical failures are excluded; each exclusion is counted and listed.
- **FR-007**: Mocks never count as real models: every observation is labelled mock; no figure is reported as a model
  result.
- **FR-008**: A silent switch MUST be counted for every observation whose provider label is not `mock`; an automatic
  resend MUST be counted for every uncertain-delivery cell with more than one provider call.
- **FR-009**: The result MUST hold no prompt or reply text; schedules hold only fault parameters.

### Key Entities

- **Cell**: fault, policy, schedule, expected state, observation (exit, terminal state, label, provider calls),
  repeats.
- **E14 result**: outcome, primary share, violations, determinism, coverage.

## Success Criteria *(mandatory)*

- **SC-001**: 21 of 21 cells defined with a frozen expected state.
- **SC-002**: 100% of planted violations (label, resend, state, nondeterminism) are named.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e14` passes.

## Assumptions

- The provider command and its `--provider mock:<schedule>` option come with MG-685 before MG-769; the frozen run
  verifies the adapter against that command (known issue until then).
- Seeds: the mock is deterministic; the manifest's seeds are recorded but do not change the grid.
