# Provider Metadata Checklist: MG-1362

**Purpose**: Unit tests for the requirements on assumed limit labels, the retirement date and its change, old snapshots,
project safety and the split
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is "assumed" defined by who stated the value (provider, person, neither) rather than by the family name alone? [Completeness, Spec §FR-001, §FR-002] (met: FR-001/FR-002: assumed whenever neither provider nor person stated it; US1 scenarios 1-4)
- [x] CHK002 - Are all screen texts for the retirement line given (scheduled, changed, overdue, retired, not stated, local)? [Completeness, Spec §US2, Contract] (met: contracts/retirement-view.md table gives all six texts; US2 scenarios 1-3, 5)
- [x] CHK003 - Is the source of the date named (the provider's model list) and is the deprecation time excluded? [Completeness, Spec §FR-003, §Clarifications] (met: FR-003 (provider's model list); Clarifications Q3 excludes the deprecation time)

## Requirement Clarity

- [x] CHK004 - Is the date's display form fixed (UTC calendar date) so tests can compare text? [Clarity, Spec §FR-004, §Clarifications] (met: Clarifications Q2 and FR-004: UTC calendar date YYYY-MM-DD)
- [x] CHK005 - Is the lifetime of the "changed from" note stated? [Clarity, Spec §FR-004, §Clarifications] (met: Clarifications Q1 and FR-004: until a later refresh gives the same date again)
- [x] CHK006 - Is the table-only family case decided (assumed or not)? [Clarity, Spec §US1 scenario 4] (met: US1 scenario 4: table-only family is assumed with the table as source)

## Requirement Consistency

- [x] CHK007 - Does the "assumed" rule agree with the MG-2577 limits view on main? [Consistency, Plan §Summary, Research] (met: plan Summary and research decision 2: the labels come from limitsView (MG-2577))
- [x] CHK008 - Do the overdue and retired cases agree with the provider's rule that the state, not the date, says retired? [Consistency, Spec §Edge Cases, Research] (met: Edge Cases fourth/second bullets and data-model rule order (state retired first; past date = overdue))
- [x] CHK009 - Does keeping the previous date agree with FR-006 (no project change)? [Consistency, Plan §Design 4] (met: plan Design 4: previous date kept in the saved metadata in provider settings only (FR-006))

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..SC-005 countable on planted data? [Measurability, Spec §SC-001..005] (met: SC-001 (2 of 2 / 0 of 2), SC-002, SC-003 (0 bytes), SC-004, SC-005 (zero requests))
- [x] CHK011 - Is "songs and revisions unchanged" measurable as bytes? [Measurability, Spec §SC-003] (met: SC-003: byte-identical songs and revisions)

## Scenario and Edge Coverage

- [x] CHK012 - Is an unreadable date covered? [Coverage, Spec §Edge Cases] (met: Edge Cases first bullet and FR-005)
- [x] CHK013 - Is an old snapshot without a date covered, with no automatic refresh? [Coverage, Spec §Edge Cases, §FR-007, §FR-008] (met: Edge Cases third bullet, FR-007 and FR-008)
- [x] CHK014 - Is a refresh to another model covered (no stale change note)? [Coverage, Gap] (met: Edge case added at checklist review: another model gives no change note (plan Design 4, data-model store transition))
- [x] CHK015 - Are local models covered? [Coverage, Spec §US2 scenario 5] (met: US2 scenario 5 and contract local text)

## Non-Functional, Dependencies and Split

- [x] CHK016 - Are accessibility requirements stated for the new row and the labels? [Accessibility, Gap] (met: FR-011 added at checklist review (accessible names and descriptions; the word in text))
- [x] CHK017 - Is "no provider contact" stated for the screen and the tests? [Privacy, Spec §FR-008, §FR-009, §SC-005] (met: FR-008, FR-009 and SC-005)
- [x] CHK018 - Are the Qt-free core part and the studio-window part named with estimates? [Assumption, Plan §Summary] (met: plan Summary table: MG-1362 (core + service, ~1.5 h) and MG-1362-gui (~1.5 h))
