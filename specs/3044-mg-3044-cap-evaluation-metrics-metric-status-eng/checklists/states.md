# Lead-State Requirements Checklist: MG-3044

**Purpose**: Check the lead-lookup state requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Clarity

- [ ] CHK001 - Are the four states defined so every listed song with a readable file gets exactly one? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is the boundary between no_match and invalid stated for names and for `#N` values? [Clarity, Spec §FR-001]
- [ ] CHK003 - Is the failed-row status text fully specified (prefix, state word, reason)? [Clarity, Spec §FR-002]
- [ ] CHK004 - Is it stated how "missing" is told apart from a run without a lead map? [Clarity, Spec §FR-003, Clarifications]

## Consistency

- [ ] CHK005 - Do the spec's "reason text unchanged" and the plan's data model agree on the no_match reason? [Consistency, Spec §FR-002, data-model.md]
- [ ] CHK006 - Do the five-song counts of User Story 1 match the state rules (D and E both invalid)? [Consistency, Spec §US1]
- [ ] CHK007 - Do the summary counts add up to the row count, and is that stated? [Consistency, Spec §FR-003, contracts]

## Coverage and Non-Regression

- [ ] CHK008 - Are io and parse failures, map refusals and the drum-part mode each given a result? [Coverage, Spec §Edge Cases]
- [ ] CHK009 - Is it stated that scored rows, values, columns and the summary without a map do not change? [Completeness, Spec §FR-002, FR-004, SC-003]
- [ ] CHK010 - Are the readers of the table (range profiles) and of the summary (the catalogue schema) named with what they see? [Dependency, Spec §Background, FR-003]
- [ ] CHK011 - Is the reading of "metric.status" stated as an assumption, with the per-metric cells left unchanged? [Assumption, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK012 - Is each planted wrong report of FR-005 defined as one precise edit? [Measurability, Spec §FR-005]
- [ ] CHK013 - Are the song kinds covered stated? [Coverage, Spec §Edge Cases]
