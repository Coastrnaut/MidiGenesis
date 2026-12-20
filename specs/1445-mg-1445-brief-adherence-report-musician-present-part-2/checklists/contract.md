# Requirements Quality Checklist: adherence asks list (MG-1445)

**Purpose**: Unit tests for the requirements of the asks part (contract, offline/privacy, test coverage)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is every source of an unmeasured ask enumerated (prompt mood, plan mood/themes, brief asks, role_ranges, chromaticism, MGL labels)? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK002 - Are the output fields of one ask row (name, source, requested, status, reason) specified? [Completeness, Spec §FR-002, contracts/adherence-asks.md]
- [x] CHK003 - Are the totals and their relation (total = met + not_met + unmeasured) specified? [Completeness, Spec §FR-006]
- [x] CHK004 - Are the validation limits and error codes of the new brief field `asks` specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is "control attribute" defined so a reader knows which items get met/not met? [Clarity, Spec Assumptions]
- [x] CHK006 - Is it stated when a measured item becomes unmeasured (key verdict not run)? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the order of asks defined so the output is deterministic? [Clarity, Spec Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the "existing parts unchanged" rule consistent with adding unmeasured asks (no score weight change)? [Consistency, Spec §FR-007]
- [x] CHK009 - Are the CLI and MCP outputs required to carry the same asks part, and is the MCP declared-schema decision stated? [Consistency, Spec §FR-001, Clarifications]
- [x] CHK010 - Is the behaviour of an MGL brief stating only unmeasured labels consistent between spec edge cases and plan research? [Consistency, research.md]

## Acceptance Criteria Quality

- [x] CHK011 - Is the ledger AC-2 fail condition (ask dropped or counted as met) covered by a measurable success criterion? [Acceptance, Spec §SC-001, §SC-002]
- [x] CHK012 - Is the named test `cli.adherence.unmeasured_listed` tied to concrete inputs (prompt, JSON brief, MGL brief)? [Traceability, quickstart.md]

## Scenario & Edge Case Coverage

- [x] CHK013 - Are briefs with only unmeasurable asks covered? [Edge Case, Spec Edge Cases]
- [x] CHK014 - Is the `--findings` interaction with role_ranges/chromaticism specified? [Coverage, Spec US1 scenario 3]
- [x] CHK015 - Are duplicate free-text asks and empty mood/theme lists covered? [Edge Case, Spec Edge Cases]

## Non-Functional (offline, privacy, CHART)

- [x] CHK016 - Is it stated that the report stays offline and contacts no model? [Non-functional, Spec §FR-009]
- [x] CHK017 - Is it stated that no metric or CHART value changes? [Non-functional, Spec §FR-007, plan Constitution Check]
- [x] CHK018 - Are free-text asks bounded in size so the report cannot grow without limit? [Non-functional, Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state and does not change markers.
