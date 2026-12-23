# Damaged Kept Record Checklist: A damaged kept candidate is named and the rest stay usable

**Purpose**: Requirements quality for MG-4186 (reading kept candidates past damaged records)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all per-record failure kinds that must be set aside listed, and separated from whole-store failures? [Completeness, Spec §FR-001, §FR-008]
- [ ] CHK002 - Is each damaged record's reason code tied to the failing check? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are both places (the tab and the command line) given requirements for the damaged list? [Completeness, Spec §FR-006, §FR-007]
- [ ] CHK004 - Is the command's syntax, default branch, output fields and exit code specified? [Completeness, Spec §FR-007, Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "its number" defined precisely enough that two readers count the same? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "nothing is deleted" stated as no delete, rewrite or addition of stored records and events? [Clarity, Spec §FR-004]
- [ ] CHK007 - Is the refusal for applying or discarding a damaged record named by its code and by the tab's behaviour? [Clarity, Spec §FR-005]
- [ ] CHK008 - Is the place of damaged rows in the tab stated? [Clarity, Spec §FR-006, Clarifications]

## Requirement Consistency

- [ ] CHK009 - Do FR-003 (readable ones unchanged) and FR-006 (extra rows) agree on the order of the readable rows? [Consistency]
- [ ] CHK010 - Are the scope limits (validate, health, MCP and the child edit out) consistent between Clarifications and Assumptions? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 - Are the success criteria counts (2 of 2, 1 of 1, 0, 0) objectively measurable? [Measurability, Spec §SC-001..004]
- [ ] CHK012 - Does each acceptance scenario name a planted fault its test must catch? [Acceptance Criteria, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are all-damaged, damaged parent, discarded, re-kept, store failure and old records covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the no-damage case defined for the command (empty list, no line)? [Coverage, Spec §US2.3]

## Non-Functional

- [ ] CHK015 - Is it required that the words never contain stored record bytes? [Security, Spec §FR-009]
- [ ] CHK016 - Is it stated that reading opens the song read-only and contacts nothing? [Non-Functional, Spec §FR-007, Plan Constitution Check]

## Dependencies & Assumptions

- [ ] CHK017 - Are the other agents' areas that must not change, and slot 6's agreement, recorded? [Assumption, Spec §Assumptions]
