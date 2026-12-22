# Audition Requirements Checklist: MG-3309

**Purpose**: Requirements quality for held-key stops on focus change and destroy, the next press, the strip and the planted variant
**Created**: 2026-12-22
**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are the stop, the silent late release and the next press all stated as separate requirements? [Completeness, Spec §FR-001..003]
- [ ] CHK002 Is the destroy case stated with its expected events? [Completeness, Spec §FR-004]
- [ ] CHK003 Is the strip covered with its own observable outcome (active state, stop reason)? [Completeness, Spec §FR-005, Clarifications]

## Requirement Clarity

- [ ] CHK004 Are "stops at once" and "sends nothing" expressed as exact event counts? [Clarity, Spec §SC-002]
- [ ] CHK005 Is the way focus moves away defined for the check? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is the AC's title explained against the concrete ask it stands for? [Ambiguity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK007 Is the auto-repeat rule of MG-416 kept consistent with the new scenarios? [Consistency, Spec §Edge Cases]
- [ ] CHK008 Is the strip's stop reason the same name the strip already reports? [Consistency, Spec §US1 AC3]

## Acceptance Criteria Quality

- [ ] CHK009 Are the success criteria countable (0 stuck notes, exact on/off sequences, 1 of 1 planted)? [Measurability, Spec §SC-001..003]
- [ ] CHK010 Does the planted variant name exactly what is reverted? [Clarity, Spec §FR-006]

## Coverage, Dependencies and Assumptions

- [ ] CHK011 Is the application-deactivation case explicitly out of scope with its owner named? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is it stated that no shortcut, menu item or stored format changes? [Scope, Spec §Assumptions]
- [ ] CHK013 Are the two keyboards' owning features (MG-416, MG-520) named? [Dependency, Spec §Design basis]

## Notes

- `/speckit-implement` reads these markers and does not change them.
