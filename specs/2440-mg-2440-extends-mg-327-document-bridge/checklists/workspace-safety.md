# Workspace Safety Checklist: MG-2440 stale gesture reapply

**Purpose**: Review the requirements for keeping the workspace rules intact when a stale gesture is listed and reapplied
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 Are the stale, lock, read-only and validation refusals that a reapply must keep each named? [Completeness, Spec §FR-004]
- [ ] CHK002 Is "nothing is stored" on a clash defined to cover the head and the undo state? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK003 Is it stated how a caller obtains the clashing items and the intervening list when the reapply is refused? [Gap, Spec §FR-003]
- [ ] CHK004 Is the label of the stored version specified exactly? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK005 Is "the person's change" defined as base-to-edited with the base's plan and constraints kept? [Clarity, Spec §Clarifications]
- [ ] CHK006 Are the clash kinds listed by name rather than described loosely? [Clarity, Spec §FR-003]
- [ ] CHK007 Is the history bound (1000 versions, `truncated`) stated with its effect on reapply? [Clarity, Spec §Clarifications, §Edge Cases]

## Requirement Consistency

- [ ] CHK008 Do FR-005 (no behaviour change) and the Scope section agree that the stale refusal itself stays? [Consistency, Spec §FR-005, §Scope]
- [ ] CHK009 Do the refusal codes in the spec match the contract (`ws.reapply.base`, `ws.reapply.conflicts`, `ws.bridge.noop`)? [Consistency, contracts/stale-reapply.md]

## Acceptance Criteria Quality

- [ ] CHK010 Are SC-001 counts (1 stored version, 0 on each of 4 refusals) traceable to acceptance scenarios? [Measurability, Spec §SC-001]
- [ ] CHK011 Is each AC's planted fault described concretely enough to fail the test? [Measurability, Spec §FR-007, research R4]

## Scenario and Edge Coverage

- [ ] CHK012 Are the empty listing (head is the base) and the foreign base cases both covered? [Coverage, Spec §US1]
- [ ] CHK013 Is a head that moves again during reapply covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is a lock added by the intervening change covered as a clash? [Coverage, Spec §US2 AS3]

## Non-Functional and Constraints

- [ ] CHK015 Is the Qt-free, network-free placement in the core stated? [Constraint, Spec §FR-008]
- [ ] CHK016 Is it stated that no stored song, seeded output or golden changes? [Constraint, Spec §FR-005, §SC-004]

## Dependencies and Scope

- [ ] CHK017 Is the GUI part named as out of scope with a proposed split id title? [Scope, Spec §Scope]
- [ ] CHK018 Are the reused rules (MG-384 merge, MG-328 plan detachment) named as dependencies? [Dependency, Spec §Assumptions, §Edge Cases]

## Notes

- `/speckit-implement` reads these markers and does not change them.
