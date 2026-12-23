# Lock Lift Requirements Quality Checklist: MG-1610

**Purpose**: Unit tests for the requirements of clearing a lock and editing in two versions
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is "attributed" defined by named record fields? [Completeness, Spec §FR-004]
- [x] CHK002 - Is each refused attempt paired with its refusal code? [Completeness, Spec §US1]
- [x] CHK003 - Is "nothing stored" defined (head and history)? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is "the person" distinguished from agents and from the non-interactive command line? [Clarity, Spec §FR-001, §Edge Cases]
- [x] CHK005 - Is it clear that the second step may be made by any permitted caller? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK006 - Are FR-001..FR-003 consistent with the existing service rules named in the Assumptions? [Consistency, Spec §Assumptions]
- [x] CHK007 - Is the operation name consistent between FR-004 and the scenarios? [Consistency]

## Acceptance Criteria Quality

- [x] CHK008 - Do both ledger fail texts (no attribution; one combined commit) map to a scenario? [Traceability, Spec §SC-003]
- [x] CHK009 - Are SC-001 and SC-002 countable? [Measurability, Spec §SC]

## Scenario and Edge Coverage

- [x] CHK010 - Is a staged (not committed) combined change covered? [Coverage, Spec §Clarifications]
- [x] CHK011 - Is a lock change that edits other, unlocked material in the same step addressed? [Coverage, Gap]
- [x] CHK012 - Is the order of the two refusals for an agent sending a combined change stated? [Coverage, Gap]

## Non-Functional and Dependencies

- [x] CHK013 - Are offline, no-spend and unchanged-replay rules stated? [Assumption, Spec §FR-006]
- [x] CHK014 - Is the "no product change expected; fix stays here" assumption explicit? [Assumption, Spec §Assumptions]

## Notes

- Review 2026-12-22: 14/14 ticked. Fixes: Edge Cases bound the rule to material locked before the change (CHK011) and state the
  refusal order for an agent's combined change (CHK012).
- `/speckit-implement` reads checklist state but does not change markers.
