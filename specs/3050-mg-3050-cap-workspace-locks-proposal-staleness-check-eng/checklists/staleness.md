# Requirements Quality Checklist: Parts that no longer fit the song around them (MG-3050)

**Purpose**: Unit tests for the requirements on proposal states, stale parts and unchanged refusals
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done. Every item was
reviewed against spec, plan and contract on 2026-12-21, before the analysis.

## Requirement Completeness

- [x] CHK001 - Are all states of a waiting proposal listed, with exactly one per proposal? [Completeness, Spec §FR-001]
- [x] CHK002 - Is it stated what a stale proposal and a stale part must name? [Completeness, Spec §FR-002, §FR-004]
- [x] CHK003 - Is it stated where the musician sees each of them? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 - Is "dependent" defined by musical facts that can be compared? [Clarity, Spec §FR-004, Assumptions]
- [x] CHK005 - Is it clear which version unchanged notes are compared with? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK006 - Is "disjoint proposals admitted" expressed as an agreement between check and acceptance? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK007 - Do the three ledger criteria map to the same requirements without contradiction? [Traceability, Spec §Input, §FR-001..FR-004]
- [x] CHK008 - Is it consistent that the check stores nothing while the acceptance records refusals? [Consistency, Spec §FR-007, Edge Cases]

## Safety

- [x] CHK009 - Is it stated that no refusal, lock or approval gets weaker, and that codes stay the same? [Safety, Spec §FR-005]
- [x] CHK010 - Is a named test required for the refused conflicting proposal? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are drums, no proposals, an unreadable start version, respelled chords and promotion covered? [Coverage, Spec §Edge Cases, Clarifications, Assumptions]

## Acceptance Criteria Quality

- [x] CHK012 - Is every criterion countable? [Measurability, Spec §SC-001..SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
