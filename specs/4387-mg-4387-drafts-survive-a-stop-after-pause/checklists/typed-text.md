# Typed Text Checklist: Drafts survive when the program stops after a pause

**Purpose**: Check that the requirements for typed text in the records of a run are complete, clear and testable
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the code. The boxes stay open for an independent reader.

## Requirement Completeness

- [ ] CHK001 Is every place listed that writes a record without typed text, and is each one either covered or left out for a reason? [Completeness, Spec §FR-002, Research R5]
- [ ] CHK002 Is it stated what "typed text" includes, and what is kept elsewhere? [Completeness, Words, Assumptions]
- [ ] CHK003 Is a pause covered that comes into force later than the press? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK004 Is "newest record" clear: of which branch, and at which moment? [Clarity, Spec §FR-001, §FR-004]
- [ ] CHK005 Is "stores first" clear about the order of storing and pausing? [Clarity, Spec §FR-005]
- [ ] CHK006 Is "the program is killed" defined in the same way for all checks? [Clarity, Spec test table]

## Requirement Consistency

- [ ] CHK007 Is the difference from MG-4405 (text of an older version) named and explained? [Consistency, Spec §FR-003, Assumptions]
- [ ] CHK008 Do the requirements agree with the rule of MG-4350 that only the window's own close counts as a normal close? [Consistency, Spec §FR-009, Research R2]
- [ ] CHK009 Is it consistent that a record asked for by a command stays without text? [Consistency, Edge Cases, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 Is there for each requirement a check that its planted fault turns red, although an older text comes back after a record without text (FR-012), and does the spec say where one fault turns several checks red? [Measurability, Spec test table]
- [ ] CHK011 Are all three acceptance criteria of the ledger found in the test table? [Traceability, Spec test table]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are an emptied brief and a song without any typed text covered? [Edge Case, Spec Edge Cases]
- [ ] CHK013 Are damaged text and a full disk covered, each with what the person sees? [Exception Flow, Spec §FR-006, §FR-008]
- [ ] CHK014 Is it said which text that an older program hid comes back (FR-012), and which doesn't, and why? [Recovery, Spec Edge Cases]
- [ ] CHK015 Is typed text on two branches covered? [Coverage, Spec §FR-007]

## Dependencies & Assumptions

- [ ] CHK016 Are the changes to the described behaviour of passed features kept as amendments, not as edits? [Dependency, Spec Assumptions, Plan §7]
- [ ] CHK017 Are the neighbors in the same files named, with what each of them owns? [Dependency, Spec Assumptions, Plan Neighbours]
- [ ] CHK018 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-011, Assumptions]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
