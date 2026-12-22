# Provider Metadata Checklist: MG-1362

**Purpose**: Unit tests for the requirements on assumed limit labels, the retirement date and its change, old snapshots,
project safety and the split
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is "assumed" defined by who stated the value (provider, person, neither) rather than by the family name alone? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Are all screen texts for the retirement line given (scheduled, changed, overdue, retired, not stated, local)? [Completeness, Spec §US2, Contract]
- [ ] CHK003 - Is the source of the date named (the provider's model list) and is the deprecation time excluded? [Completeness, Spec §FR-003, §Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is the date's display form fixed (UTC calendar date) so tests can compare text? [Clarity, Spec §FR-004, §Clarifications]
- [ ] CHK005 - Is the lifetime of the "changed from" note stated? [Clarity, Spec §FR-004, §Clarifications]
- [ ] CHK006 - Is the table-only family case decided (assumed or not)? [Clarity, Spec §US1 scenario 4]

## Requirement Consistency

- [ ] CHK007 - Does the "assumed" rule agree with the MG-2577 limits view on main? [Consistency, Plan §Summary, Research]
- [ ] CHK008 - Do the overdue and retired cases agree with the provider's rule that the state, not the date, says retired? [Consistency, Spec §Edge Cases, Research]
- [ ] CHK009 - Does keeping the previous date agree with FR-006 (no project change)? [Consistency, Plan §Design 4]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-001..SC-005 countable on planted data? [Measurability, Spec §SC-001..005]
- [ ] CHK011 - Is "songs and revisions unchanged" measurable as bytes? [Measurability, Spec §SC-003]

## Scenario and Edge Coverage

- [ ] CHK012 - Is an unreadable date covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is an old snapshot without a date covered, with no automatic refresh? [Coverage, Spec §Edge Cases, §FR-007, §FR-008]
- [ ] CHK014 - Is a refresh to another model covered (no stale change note)? [Coverage, Gap]
- [ ] CHK015 - Are local models covered? [Coverage, Spec §US2 scenario 5]

## Non-Functional, Dependencies and Split

- [ ] CHK016 - Are accessibility requirements stated for the new row and the labels? [Accessibility, Gap]
- [ ] CHK017 - Is "no provider contact" stated for the screen and the tests? [Privacy, Spec §FR-008, §FR-009, §SC-005]
- [ ] CHK018 - Are the Qt-free core part and the studio-window part named with estimates? [Assumption, Plan §Summary]
