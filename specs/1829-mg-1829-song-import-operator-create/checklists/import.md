# Import Requirements Quality Checklist: MG-1829

**Purpose**: Unit tests for the requirements of the score JSON import
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Is the detection rule of a score JSON stated precisely (which field, which value)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the refusal code, exit code, reason and hint all specified? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the title and history record of the imported song specified? [Completeness, Spec §FR-004a]
- [ ] CHK004 - Is the explicit format name and where it is listed specified? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK005 - Is "the same song" defined measurably (score hash, export bytes)? [Clarity, Spec §SC-001]
- [ ] CHK006 - Is "cannot read" bounded (newer schema version, broken content)? [Clarity, Spec §US2]

## Requirement Consistency

- [ ] CHK007 - Is the scope of callers that get the new reader consistent between Clarifications and the plan? [Consistency, Spec §Clarifications]
- [ ] CHK008 - Is FR-004 (other JSON stays a plan) consistent with the edge case for JSON that is neither? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 - Does the ledger fail text (the round-trip step skipped) map to a scenario that would catch it? [Traceability, Spec §US1]
- [ ] CHK010 - Are SC-001..SC-003 countable? [Measurability, Spec §SC]

## Scenario and Edge Coverage

- [ ] CHK011 - Are locks in the score JSON covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Is "no folder created" on refusal stated? [Coverage, Spec §FR-003]

## Non-Functional and Dependencies

- [ ] CHK013 - Is the unchanged replay of stored projects and existing imports stated? [Assumption, Spec §FR-005]
- [ ] CHK014 - Are the shared-file dependencies with MG-1830, MG-1831 and MG-1607 named? [Dependency, Spec §Source]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
