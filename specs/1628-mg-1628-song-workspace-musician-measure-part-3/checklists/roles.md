# Phrase Roles Requirements Checklist: MG-1628

**Purpose**: Unit tests for the requirements on the roles a phrase names
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are assistant roles and the other kinds of author (person, import, system) all covered? [Completeness, Spec §FR-001, §FR-002] (met: FR-001 roles; FR-002 person, import, system)
- [x] CHK002 Is the order of the roles defined? [Completeness, Spec §FR-001] (met: FR-001: order they first changed the phrase)

## Requirement Clarity

- [x] CHK003 Is "produced the phrase" defined by which versions count? [Clarity, Spec §FR-001, Edge Cases] (met: FR-001 versions that changed the phrase's notes; Edge Cases other bars not counted)
- [x] CHK004 Is it stated how a planted false role list is treated? [Clarity, Clarifications] (met: Clarifications: record check refuses it, code lineage.roles)

## Requirement Consistency

- [x] CHK005 Is "existing fields and checks unchanged" consistent with a new check code? [Consistency, Spec §FR-004, Clarifications] (met: FR-004 fixed in review: existing checks unchanged, one check added)
- [x] CHK006 Does the On main paragraph agree with what remains to build? [Consistency, Spec §On main] (met: On main paragraph: steps carry role; missing is the short list and the test)

## Scenario and Edge Coverage

- [x] CHK007 Are person-only, imported and repeated-role phrases covered? [Coverage, Scenario 2, Edge Cases] (met: Scenario 2 person-only; Edge Cases import and repeated role)
- [x] CHK008 Is the open-record (unreadable version) case covered? [Coverage, Scenario 3, §FR-003] (met: Scenario 3 and FR-003: only roles read, record stays open)

## Dependencies and Constraints

- [x] CHK009 Is it stated that nothing new is stored and no prompt or transcript is read? [Assumption, Clarifications] (met: Clarifications derived not stored; Assumptions no prompt or transcript read)
- [x] CHK010 Are song kinds, offline, no spend and no metric rows stated? [Assumption] (met: Assumptions: workspace songs, offline, no spend, no metric rows)

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
