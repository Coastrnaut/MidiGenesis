# Provenance and Data Integrity Requirements Checklist: plan origin on compiled versions

**Purpose**: Unit tests for the requirements text on recording which model wrote a compiled plan
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate; it does not mean implemented.

## Requirement Completeness

- [ ] CHK001 Are both stored fields (model label, audit id) and where they appear named? [Completeness, Spec §FR-001, §FR-006]
- [ ] CHK002 Is every refusal condition for a named audit row listed with its error code? [Completeness, Spec §FR-002]
- [ ] CHK003 Is it stated which version carries the origin when one compile writes two versions (music, then plan-declared locks)? [Gap]
- [ ] CHK004 Is what is never stored (prompts, answers, request ids, credentials) stated? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK005 Are the label validity rules given concretely (length, characters, key-like prefix)? [Clarity, Spec §FR-005]
- [ ] CHK006 Is "a plan typed by the person" defined operationally (no audit id named)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK007 Is the plan origin kept distinct from the version author, without contradicting the author rules? [Consistency, Spec §Clarifications]
- [ ] CHK008 Are the mock-label rule and the "mocks never count as real models" rule consistent? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK009 Does each success criterion name the planted failure it would catch? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK010 Is "nothing stored" measurable for refused compiles (version count unchanged)? [Measurability, Spec §SC-003]

## Edge Case Coverage

- [ ] CHK011 Are old versions without an origin and tampered stored origins covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Is an origin on a non-compile change covered? [Edge Case, Spec §FR-004]

## Dependencies and Assumptions

- [ ] CHK013 Is the dependency on the existing provider audit log and its row identity stated? [Dependency, Spec §Key Entities]
- [ ] CHK014 Is the absence of a schema migration stated as an assumption? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
