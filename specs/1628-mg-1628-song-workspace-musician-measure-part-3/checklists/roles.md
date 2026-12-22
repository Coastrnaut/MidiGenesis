# Phrase Roles Requirements Checklist: MG-1628

**Purpose**: Unit tests for the requirements on the roles a phrase names
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are assistant roles and the other kinds of author (person, import, system) all covered? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is the order of the roles defined? [Completeness, Spec §FR-001]

## Requirement Clarity

- [ ] CHK003 Is "produced the phrase" defined by which versions count? [Clarity, Spec §FR-001, Edge Cases]
- [ ] CHK004 Is it stated how a planted false role list is treated? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK005 Is "existing fields and checks unchanged" consistent with a new check code? [Consistency, Spec §FR-004, Clarifications]
- [ ] CHK006 Does the On main paragraph agree with what remains to build? [Consistency, Spec §On main]

## Scenario and Edge Coverage

- [ ] CHK007 Are person-only, imported and repeated-role phrases covered? [Coverage, Scenario 2, Edge Cases]
- [ ] CHK008 Is the open-record (unreadable version) case covered? [Coverage, Scenario 3, §FR-003]

## Dependencies and Constraints

- [ ] CHK009 Is it stated that nothing new is stored and no prompt or transcript is read? [Assumption, Clarifications]
- [ ] CHK010 Are song kinds, offline, no spend and no metric rows stated? [Assumption]

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
