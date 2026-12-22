# Disclosure and Cloud Offer Requirements Quality Checklist: MG-1291

**Purpose**: Unit tests for the switch disclosure and the explicit cloud offer
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Switch disclosure

- [ ] CHK001 - Is "switch" defined (recipient or model change) and the first recipient of a session excluded with a reason? [Clarity, Spec §FR-001, §Clarifications]
- [ ] CHK002 - Are the disclosure's fields and the exact uncertainty line defined? [Completeness, Spec §FR-002, §Clarifications]
- [ ] CHK003 - Is "stale" defined by destination and model mismatch? [Clarity, Spec §FR-003]
- [ ] CHK004 - Is the order of consent and disclosure stated so neither replaces the other? [Consistency, Spec §FR-004]

## Cloud offer

- [ ] CHK005 - Is "local check" defined, and the case with no cloud recipient set up covered? [Clarity, Spec §FR-005, §Edge Cases]
- [ ] CHK006 - Is "exactly one request with the shown scope" defined (which fields must match, what a second request needs)? [Measurability, Spec §FR-006, §SC-002]
- [ ] CHK007 - Are decline, no answer, repeated failure and failed accepted request covered? [Coverage, Spec §US2, §Edge Cases]
- [ ] CHK008 - Is the implicit or automatic switch refusal stated with its code? [Clarity, Spec §FR-007]

## Compatibility, tests, split

- [ ] CHK009 - Is it stated that nothing new is stored and stored choices replay unchanged? [Constraint, Spec §FR-009, §Clarifications]
- [ ] CHK010 - Are both planted faults named and tied to the named test? [Traceability, Spec §FR-010]
- [ ] CHK011 - Is the window part scoped as a studio-window split? [Scope, Spec §US3, §FR-008]
- [ ] CHK012 - Is the proposed split by size stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
