# Feature Specification: MG-1360 Bounded local reasoning: complete plans, split usage and an honest limit reason

**Feature Branch**: `feat/spec-ahead-3` (spec directory `1360-mg-1360-privacy-provider-provider-keys-and-connection-system-guard`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1360 (CAP-0074, system: guard). (a) Compare complete parsable local plans with and without
bounded reasoning on the same briefs; record separate visible and reasoning usage when available and a typed reason on
limit; plant a syntactically complete empty arrangement. (b) Known fixtures exercise reasoning-heavy answers under bounded
caps; compare stop reason and valid plan; plant a healthy short answer misdiagnosed as reasoning exhaustion."

**Context**: A local reasoning model can spend its whole output limit thinking and return no plan, or a plan that parses
but holds no music. The benchmark's local plan arms already record usage and stop reasons, and the provider layer
already refuses to name hidden reasoning as a cause unless the server reported a breakdown (MG-1293). What is missing:
running the local arm with a bounded reasoning setting, counting only plans that are both parsable and non-empty as
complete, keeping visible and reasoning usage apart, a typed reason when the limit was hit, and a side-by-side report of
the same briefs with and without reasoning.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: What exactly is "a visible answer was produced" for the limit reason? → A: The answer text has at least one
  character that is not white space, or the answer holds a tool call; visible output tokens alone are not used, because
  some servers report none (FR-004).
- Q: How is "visible tokens" computed? → A: Output tokens minus reasoning tokens, only when the server reported a
  breakdown; reasoning greater than output marks the split "inconsistent" (FR-003, Edge Cases).
- Q: Which reasoning levels are offered? → A: off, low, medium, high, sent as the request's reasoning value; "off" is
  sent explicitly (not the same as absent, which sends nothing as today) so that the off side of a pair is a recorded
  choice (FR-001).
- Q: Does an empty arrangement count as a failed cell? → A: No. The cell keeps its status (it compiled), and the pair
  report counts it apart as "empty arrangement", like the counted-apart song flags (FR-002).
- Q: How is the pair report requested? → A: One studio command over two saved benchmark reports; it writes nothing and
  sends nothing (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Same briefs, with and without bounded reasoning (Priority: P1)

The system runs the local plan arm twice on the same briefs and seeds, once with reasoning off and once with a bounded
reasoning setting, and produces a pair report: for each brief and seed, whether each run gave a complete plan, its stop
reason, its typed limit reason and its usage split.

**Why this priority**: Without the pair report nobody can tell whether bounded reasoning helps or only burns the limit.

**Independent Test**: Two benchmark reports built from a scripted local stand-in (no real model): pairs that both
complete, one where only the off run completes, and one planted pair whose bounded run returns a syntactically complete
plan with an empty arrangement.

**Acceptance Scenarios**:

1. **Given** two reports of the same briefs and seeds, **When** the pair report is made, **Then** every brief and seed
   appears once with both sides, and the counts of complete plans per side are given.
2. **Given** a plan that parses but has no notes in any section, **When** it is counted, **Then** it is not complete and
   is labelled "empty arrangement".
3. **Given** a run where the server reported a reasoning breakdown, **When** usage is shown, **Then** visible and
   reasoning tokens are given separately; **Given** no breakdown, **Then** the split is "not reported", never zero.
4. **Given** reports whose briefs, seeds or arm differ, **When** the pair report is asked for, **Then** it is refused
   with the differing item named.

---

### User Story 2 - An honest reason when the limit is hit (Priority: P1)

For every local cell the system records a typed limit reason: none (the answer ended normally), reasoning (the limit was
hit, a breakdown was reported and no visible answer was produced), output (the limit was hit while a visible answer was
being written) or unknown (the limit was hit and no breakdown was reported).

**Why this priority**: Calling a healthy short answer "reasoning exhaustion" would mislead every later decision.

**Independent Test**: Fixture replies: reasoning-heavy answers cut at the limit with and without a breakdown, an answer
cut while writing, and a healthy short answer that ended normally.

**Acceptance Scenarios**:

1. **Given** an answer that ended normally, however short, **When** the reason is set, **Then** it is none.
2. **Given** the limit hit with a reported breakdown and no visible answer, **Then** the reason is reasoning.
3. **Given** the limit hit with visible text, **Then** the reason is output.
4. **Given** the limit hit with no breakdown, **Then** the reason is unknown, and no message names reasoning as the cause.

### Edge Cases

- A breakdown reporting zero reasoning tokens: reported (split shows 0 reasoning), not "not reported".
- Reasoning tokens larger than output tokens (a damaged report): the split is refused for that cell as "inconsistent
  usage", the cell's other fields kept.
- A Claude arm asked for a local reasoning setting: refused before any send (the setting applies to local arms only).
- An old report without the new fields: read unchanged; the pair report treats its cells as "reasoning setting not
  recorded" and refuses to pair them with a bounded run.
- A cell that failed before any answer: no plan; its limit reason is unknown when the failure was the output limit
  without a breakdown, reasoning with one, and none for any other failure.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The local plan arms MUST accept a reasoning setting (off, low, medium or high, each sent explicitly);
  absent = nothing sent, as today, and the report then has no new field.
- **FR-002**: A plan MUST count as complete only when it parses, compiles and the arrangement holds at least one note; a
  parsable plan with no notes is "empty arrangement".
- **FR-003**: Each local cell of a run with a reasoning setting (FR-001) MUST record visible and reasoning output tokens separately when the server reported a
  breakdown, and "not reported" otherwise; never a zero for an unreported value.
- **FR-004**: Each local cell of a run with a reasoning setting MUST record a typed limit reason: none, reasoning, output or unknown, by the rules of
  User Story 2, judged on the response that ended the cell (earlier repaired turns stay visible in the stop reasons); "reasoning" only when the limit was hit, a breakdown was reported and no visible answer was produced.
- **FR-005**: One studio command, which writes and sends nothing, MUST produce a pair report that MUST join two reports by brief and seed for the same local arm, one with reasoning off and
  one bounded, and give per pair and in total: complete or not (with the empty-arrangement label), stop reason, limit
  reason and usage split.
- **FR-006**: The pair report MUST refuse reports whose briefs, seeds, arm or reasoning settings do not form such a pair.
- **FR-007**: Reports without the new fields MUST read and replay unchanged.
- **FR-008**: Tests use scripted stand-ins only: no real model, no provider call, zero outbound connections; mocks never
  count as real results.
- **FR-009**: Results are counts of complete plans and limit reasons, never quality claims; nothing here adds a metric
  registry row or changes what the CHART reads.

### Key Entities

- **Reasoning setting**: off | low | medium | high, per run, local arms only.
- **Cell usage split**: visible tokens, reasoning tokens, or "not reported"; "inconsistent" when damaged.
- **Limit reason**: none | reasoning | output | unknown.
- **Brief**: one benchmark prompt, named by its prompt id in the reports.
- **Pair row**: brief, seed, both sides' completeness, stop reason, limit reason, usage split.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted reports, the empty-arrangement plan is counted as not complete (0 false completes).
- **SC-002**: The planted healthy short answer gets limit reason none (0 misdiagnoses); every fixture gets its expected
  reason (4 of 4).
- **SC-003**: Every brief and seed of two matching reports appears exactly once in the pair report.
- **SC-004**: 0 unreported values shown as zero.
- **SC-005**: Reports written before this feature read back with identical bytes.
- **SC-006**: 0 provider calls in the tests.

## Assumptions

- The local server takes the reasoning setting through the request's reasoning field (as the local adapter sends today
  when a value is set); a server that ignores it is visible as "not reported" usage.
- Using the setting in a registered study arm is research's protocol decision; the default is unchanged.
- About 3 h; no split proposed.
