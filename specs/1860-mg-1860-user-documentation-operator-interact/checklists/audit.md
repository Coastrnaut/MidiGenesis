# Audit Requirements Quality Checklist: MG-1860

**Purpose**: Unit tests for the requirements of the studio action audit relabel and the planned_passed rule
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.
Reviewed by the feature agent right after generation (lead brief: every item reviewed before analyze).

## Requirement Completeness

- [x] CHK001 Is the full set of rows that stay planned named, not only described? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK002 Is the studio command for every relabelled row stated or traceable to a mapping table? [Completeness, Spec §FR-001, research.md]
- [x] CHK003 Are both map places a planned value can live (rows and the planned_commands list) covered by the passed rule? [Completeness, Spec §FR-004]
- [x] CHK004 Is the fate of stale planned_commands entries for passed features stated? [Completeness, Clarifications]

## Requirement Clarity

- [x] CHK005 Is "a feature that has passed" defined by a concrete source and value (ledger state `pass`)? [Clarity, Spec §FR-004]
- [x] CHK006 Is the source of truth for "has a studio command" named (the studio command catalog)? [Clarity, Assumptions]
- [x] CHK007 Are the defect names the audit reports for both failures named? [Clarity, Spec §US2]
- [x] CHK008 Are the choices for actions with several near-matching commands (consent, provider, payload, resend) explained? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 Do the counts agree across background, user stories and success criteria (35 stale, 27 relabelled, 8 to MG-3783, 1 pending experiment row)? [Consistency, Spec §SC-001/002, §US1]
- [x] CHK010 Is the split boundary with MG-3783 consistent with the ledger split (rows needing new commands go there)? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK011 Does the acceptance test requirement state both the real-run expectation and the planted-run expectation? [Measurability, Spec §FR-006]
- [x] CHK012 Is the ledger's failing example (a planned row relabelled studio with no command) covered by a planted case? [Coverage, Spec §US2]

## Edge Cases and Constraints

- [x] CHK013 Are R6-NNN planned values, an unreadable ledger and exact versus prefix MCP keys addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is it stated that committed files are never edited by the test (planting in a scratch copy)? [Constraint, Clarifications]
- [x] CHK015 Are offline operation and no product behaviour change stated as requirements? [Non-Functional, Spec §FR-007, §Edge Cases]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
