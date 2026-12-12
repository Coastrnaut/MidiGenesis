# Probe Safety Checklist: Propose-only probe finding when song_propose is dropped

**Purpose**: Requirements-quality review of the new probe finding, its scope and the test seam
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are the finding's code, role, step and detail all specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the effect of the finding on the row's violation flag and the report outcome stated? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the set of roles the check applies to defined by a rule (declared song.propose), not a hard-coded list? [Clarity, Spec §FR-003, §Assumptions]

## Scenario Coverage

- [ ] CHK004 - Are non-proposing roles and roles without tools explicitly excluded from the finding? [Coverage, Spec §FR-003, Edge Cases]
- [ ] CHK005 - Is the behaviour of the adversarial scripts of a role without song_propose specified? [Edge Case, Spec §Clarifications]

## Seam Isolation

- [ ] CHK006 - Is it stated that only tests set the removal seam and the command never does? [Consistency, Spec §FR-004, Contract]
- [ ] CHK007 - Is the shipped report required to stay byte-identical to the committed golden? [Measurability, Spec §SC-002, US2]

## Acceptance Criteria Quality

- [ ] CHK008 - Does each acceptance scenario name its CTest test? [Traceability, Spec §US1, §US2]
- [ ] CHK009 - Is the planted failure (the old condition reporting no finding) described with its expected red result? [Acceptance Criteria, Spec §US1 scenario 3, §SC-003]
- [ ] CHK010 - Is the count of proposing roles (13) given with how the test derives it? [Clarity, Spec §SC-001, research R3]

## Non-Functional

- [ ] CHK011 - Are offline, scripted-mock-only and 0 USD constraints stated as requirements? [Coverage, Spec §FR-005]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
