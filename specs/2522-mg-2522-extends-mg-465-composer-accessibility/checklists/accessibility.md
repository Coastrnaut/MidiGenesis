# Accessibility Requirements Quality Checklist: MG-2522 Extends MG-465 Composer accessibility

**Purpose**: Unit tests for the requirements of lock words, announcements, focus retention and the narrow tab strip
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Are the exact lock words given for each region-lock aspect (all, time, edit)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the protection rule (track coverage, sounding interval, kinds) that decides "protected" stated or referenced? [Completeness, Plan R1]
- [ ] CHK003 - Is the next step given for every refusal kind, including a general fallback? [Completeness, Spec §Clarifications]
- [ ] CHK004 - Is the approval refusal text given for both Approve and Reject? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 - Is "focus identity unchanged" defined as focus widget, selection and cursor note? [Clarity, Spec §FR-005]
- [ ] CHK006 - Is "narrow" pinned to a width and "reachable" to a key and a visibility rule? [Clarity, Spec §FR-007]
- [ ] CHK007 - Is the wording for a note that has both a note/track lock and a region lock defined? [Clarity, Gap]

## Requirement Consistency

- [ ] CHK008 - Do FR-002 (read-only for full locks only) and Story 1 scenario 2 (time lock stays editable) agree? [Consistency]
- [ ] CHK009 - Does the announcement level (assertive) agree with MG-537's rule for refusals and errors? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK010 - Are the success criteria countable by a test (4 of 4 cases, 1 announcement per refusal, 100 % of tabs)? [Measurability, Spec §SC]
- [ ] CHK011 - Does each planted variant state what the passed behaviour produces and why the oracle fails on it? [Measurability, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are overlapping region locks, track-scoped locks and an unreadable lock value addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is a refusal with nothing selected addressed? [Edge Case, Plan R3]
- [ ] CHK014 - Is the case of no active accessibility client addressed? [Exception Flow, Spec §Edge Cases]

## Non-Functional and Scope

- [ ] CHK015 - Is it stated that no menu item, shortcut or stored format changes? [Scope, Spec §FR-009]
- [ ] CHK016 - Is real screen-reader output stated as out of scope with its owner-pending item? [Assumption, Spec §Assumptions]
- [ ] CHK017 - Is it stated that announcement texts are kept in memory only, never logged or persisted? [Privacy, Data Model]
