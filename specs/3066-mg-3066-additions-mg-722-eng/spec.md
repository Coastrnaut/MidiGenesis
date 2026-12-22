# Feature Specification: MG-3066 Time budget for `studio validity metamorphic` (additions to MG-722)

**Feature Branch**: `feat/r7-g095-studio-cli`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3066 rule-8 addition to passed MG-722 (studio validity commands). AC-1 (research_a R-IDEA-32123): a --max-seconds time budget returning outcome incomplete is not asserted and no --max-seconds option exists. Add --max-seconds N (0..86400) to studio validity metamorphic: checked before each metric x relation pair; once the elapsed time reaches the budget every remaining pair is listed in result.skipped with reason time_budget and not run; the result gains a time_budget record {max_seconds, stopped, pairs_not_run}; outcome incomplete (violations take precedence). Without the option the output is byte-identical. Out-of-range refused studio.usage.max_seconds (exit 2). Catalogs regenerated. Planted fault: budget ignored."

## Clarifications

### Session 2026-12-21

- Q: Does the run manifest (result.manifest) also record the budget? → A: No; the manifest is unchanged and the budget is recorded only in result.time_budget (recommended default, keeps the manifest schema stable).
- Q: Do request documents and script lines accept the option, or only the command line? → A: Every route that runs the command from its catalog accepts it as the parameter `max_seconds`, the same as the command-line option (recommended default).
- Q: In what order are the pairs skipped for the budget listed? → A: In the order they would have run (metric order, then relation order), appended after any other skipped entries found up to that point (recommended default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A census run stops at its time budget and says so (Priority: P1)

A researcher runs the metamorphic relation census (`studio validity metamorphic`) over many metrics and relations with many cases. They give `--max-seconds 600` so the run cannot take longer than about ten minutes plus one pair. When the budget is used up, the command does not start any further pair; it reports the pairs that ran, lists every pair that did not run in `result.skipped` with reason `time_budget`, records the budget in `result.time_budget`, and the outcome is `incomplete` (unless a violation was already found, which gives `violations`).

**Why this priority**: This is the whole ask (AC-1): a bounded run must never claim `pass` for pairs it did not test.

**Independent Test**: Run the census with a budget that runs out after k pairs (a test-only elapsed-time source makes this exact). Exactly k pairs are in `runs`, the rest are in `skipped` with `time_budget`, `time_budget.stopped` is true, `pairs_not_run` equals the number of skipped budget pairs and the outcome is `incomplete`. Planted fault: with the budget ignored, all pairs run and the outcome is `pass`, so the test fails.

**Acceptance Scenarios**:

1. **Given** a census of N runnable pairs and a budget that runs out after k < N pairs, **When** the command runs, **Then** `runs` holds k pairs, `skipped` holds the N − k others with reason `time_budget`, `time_budget` is `{max_seconds, stopped: true, pairs_not_run: N − k}`, the outcome is `incomplete`, and the exit code is 0.
2. **Given** `--max-seconds 0`, **When** the command runs, **Then** no pair runs, every pair is skipped with `time_budget` and the outcome is `incomplete`.
3. **Given** a budget large enough for the whole census, **When** the command runs, **Then** every pair runs, `time_budget.stopped` is false, `pairs_not_run` is 0 and the outcome is what it would be without the option.
4. **Given** a budget that runs out after a pair with a violation, **When** the command runs, **Then** the outcome is `violations`.

---

### User Story 2 - Runs without the option are unchanged (Priority: P1)

Every existing caller (experiment scripts, goldens) that does not pass `--max-seconds` gets exactly the same bytes as before: no `time_budget` key and no timing data.

**Why this priority**: MG-722 promised byte-identical output for the same seed and binary.

**Independent Test**: The existing validity tests and goldens pass unchanged.

**Acceptance Scenarios**:

1. **Given** no `--max-seconds`, **When** the census runs twice with the same seed, **Then** both outputs are byte-identical to each other and contain no `time_budget` key.

### Edge Cases

- A value that is not a whole number from 0 to 86400 (for example `-1`, `1.5`, `86401`, `abc`) is refused with `studio.usage.max_seconds`, exit 2, before any pair runs.
- Pairs that are skipped for other reasons (`audio_family`, `no_declaration`) keep their own reason and are not counted in `pairs_not_run`.
- The budget is checked only before a pair starts; a pair that has started always finishes, so a run can exceed the budget by at most one pair.
- `--component canary` accepts the budget the same way.
- Counterexample files are written only for pairs that ran.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio validity metamorphic` MUST accept `--max-seconds N`, N a whole number from 0 to 86400; any other value MUST be refused with `studio.usage.max_seconds` (exit 2) and nothing run.
- **FR-002**: With the option, the elapsed time since the census started MUST be compared with N before each metric × relation pair starts; when it has reached N, that pair and every later pair MUST NOT run and MUST each be listed in `result.skipped` as `{metric, relation, reason: "time_budget"}`.
- **FR-002a**: Pairs skipped for the budget MUST be listed in the order they would have run; request documents and script lines MUST accept the same budget as the parameter `max_seconds`.
- **FR-003**: With the option, the result MUST contain `time_budget: {max_seconds: N, stopped: bool, pairs_not_run: int}`, where `stopped` is true when at least one pair was not run for the budget.
- **FR-004**: When at least one pair was not run for the budget, the outcome MUST be `incomplete`, unless a violation was found (then `violations`).
- **FR-005**: Without the option, the output MUST be byte-identical to the output before this feature.
- **FR-006**: The command catalog (parameter and output schema) MUST list the new option and the `time_budget` record, and the generated catalogs MUST be regenerated.
- **FR-007**: The documentation of the validity commands MUST describe the option, the `time_budget` reason and its effect on the outcome.

### Key Entities

- **Time budget record**: `max_seconds` (the given N), `stopped` (whether any pair was not run for the budget), `pairs_not_run` (how many).
- **Skipped pair**: an existing entry kind `{metric, relation, reason}`; new reason value `time_budget`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a budget that runs out after k pairs, exactly k pairs run and 100% of the others are reported as skipped for the budget.
- **SC-002**: No budget-stopped run ever reports `pass`.
- **SC-003**: A run with `--max-seconds N` ends no later than N seconds plus the duration of one pair.
- **SC-004**: All existing validity tests and goldens pass unchanged.

## Assumptions

- The budget applies to `studio validity metamorphic` only; `levels` and `matrix` work on one song and finish quickly (the ask names the census).
- A budget-stopped result depends on timing, so it is not byte-reproducible; this is accepted because the option is explicit and recorded in the result.
- The test uses a test-only elapsed-time source to stop after an exact number of pairs; no real clock is needed in tests.
