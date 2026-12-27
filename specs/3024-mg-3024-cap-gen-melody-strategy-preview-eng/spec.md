# Feature Specification: MG-3024 Strategy preview flags a flat response per strategy

**Feature Branch**: `feat/spec-ahead-10` (spec directory `3024-mg-3024-cap-gen-melody-strategy-preview-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3024: strategy preview: a flat response is flagged per strategy (CX011-0029); planted run must be rejected."

The ledger text is one line ("flat response flagged per strategy"). This spec takes its smallest testable reading: a
strategy has a flat response when none of its settings and none of a few seeds changes the notes it writes. Today the
preview only says, for a value the person typed, that it had no effect (MG-653); nobody can see that a whole strategy
ignores its controls.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: How does the person ask for a response report? → A: `midigenesis preview STRATEGY --response` for one strategy and `midigenesis preview --response-role ROLE` for every enabled strategy of a role; both print one JSON document (`mg.strategy_response/1`) and write no MIDI; `--response` cannot be combined with `--out` or `--manifest`.
- Q: What about a strategy whose seed policy says the seed has no or limited effect by design? → A: The seed line records the policy; for an `independent` strategy the seed line is "by design" and is left out of the verdict, so such a strategy is flat only when its settings change nothing; `limited` and `open` seeds count as usual.
- Q: Which values are "low" and "high" for a setting? → A: The declared minimum and maximum (whole numbers for whole-number settings); an opt-in setting is tried off (its default) and on at its maximum.

### Session 2026-12-23

- Q: When is the strategy verdict flat, given single-value and by-design lines and failures? → A: (reader acac, requirements.md #6) as FR-004 says: single-value and by-design lines are not counted, and a failed line with no change gives unknown; US1 AS1 now refers to FR-004.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One strategy's response (Priority: P1)

The person asks the preview for a strategy's response. The preview tries each of the strategy's settings at its lowest,
default and highest value, and the default settings with a few seeds, all on the same bars, and reports per setting
whether the notes changed, per seed whether they changed, and one verdict for the strategy: `flat` when nothing changed
the notes, `responsive` otherwise.

**Why this priority**: it is the ask itself (CX011-0029).

**Independent Test**: a test-only strategy whose output never depends on its settings or its seed is reported `flat`
with every setting and seed "unchanged"; a built-in melody strategy whose output depends on a setting is `responsive`
and names that setting "changed".

**Acceptance Scenarios**:

1. **Given** a strategy and the response request, **Then** every declared setting has one line (low, default, high, changed or unchanged), the seed line says changed or unchanged, and the strategy verdict follows FR-004 (single-value and by-design lines are not counted; a failed line with no change gives unknown).
2. **Given** a planted report that calls a responsive strategy flat, or a flat one responsive, or drops a setting line, **Then** the test rejects it.
3. **Given** a preview without the request, **Then** its output is byte-identical to today's.

---

### User Story 2 - Every strategy of a role at once (Priority: P2)

The person asks for the response of every enabled strategy that writes a given role (for example lead) and gets one
line per strategy with its verdict and the settings that changed the notes.

**Why this priority**: "flagged per strategy" across the catalog, so flat strategies can be found without trying them one by one.

**Independent Test**: for the lead role, the list holds one line per enabled lead strategy in id order, each with a verdict that equals its single-strategy report.

**Acceptance Scenarios**:

1. **Given** a role, **Then** each enabled strategy of that role has one line whose verdict equals its single-strategy verdict.
2. **Given** an unknown role, **Then** the request is refused with the known roles.

### Edge Cases

- A strategy with no settings: only the seed line decides the verdict.
- A setting whose low and high equal its default: reported "single value", not counted as unchanged evidence; a strategy whose only evidence is single values and an unchanged seed is still flat.
- A strategy that fails to run at some value: that line says "failed" with the error code; the verdict is `unknown` when any line failed and no line changed.
- A strategy whose default run fails on the fixture (for example an `expect.infeasible` phrase plan): the report holds one line "default", failed with the error code, and the verdict `unknown`; the role list keeps the strategy (FR-005, one line each) instead of refusing the whole list. An unknown or disabled id is still refused.
- Settings typed with the request are refused (the sweep always starts from the defaults), as are the options that write files (MIDI, manifest).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preview MUST offer an opt-in response report for one strategy.
- **FR-002**: The report MUST try each declared setting at its low, default and high value with the other settings at their defaults, and the default settings at a fixed set of 3 extra seeds, all on the same bars and context.
- **FR-003**: "Changed" MUST mean the written notes differ from the default run's notes.
- **FR-004**: The verdict MUST be `flat` when no counted line changed and none failed, `responsive` when at least one changed, and `unknown` otherwise; a seed line marked "by design" is not counted.
- **FR-005**: The preview MUST offer the same verdict for every enabled strategy of one role, one line each, in id order.
- **FR-006**: Without the request, the preview output, its manifest and its MIDI file stay byte-identical; strategies, their outputs and stored songs are unchanged; offline; no provider.

### Key Entities

- **Response line**: setting (or "seed"), values tried, outcome (changed, unchanged, single value, failed).
- **Strategy response**: strategy, version, role, bars, verdict, lines.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The flat test strategy is `flat` and a named responsive built-in strategy is `responsive` naming the changing setting (backlog.mg_3024.ac01_flat_response_flagged).
- **SC-002**: Three planted reports (flat called responsive, responsive called flat, a setting line dropped) are each rejected (backlog.mg_3024.ac01_planted).
- **SC-003**: The role-wide list for lead finishes within 10 seconds on the default 8 bars.

## Assumptions

- "Response" means the notes written, not a metric score; no metric or CHART input is involved.
- The 3 extra seeds are fixed (2, 3, 4 after the default 1) so reports repeat exactly.

## Notes

- **GUI split (studio window slot)**: a flat badge in the studio Generators panel is a separate split.
