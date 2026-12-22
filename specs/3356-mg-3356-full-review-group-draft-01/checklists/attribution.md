# Attribution Requirements Checklist: Seam row attribution (MG-3356)

**Purpose**: Requirements-quality review of the track attribution, the density track, the audition bars and the unchanged-fields rule
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are the from and to tracks defined for every row with a known pitch jump? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all three attribution status values and the condition for each defined? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the density track defined together with its signed change and its null rule? [Completeness, Spec §FR-003]
- [x] CHK004 - Are both audition bars defined, including the first-bar case? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "the last melody note before" tied to a stated window and melody rule rather than left open? [Clarity, Clarifications]
- [x] CHK006 - Is "changed most" quantified (absolute per-track change of onsets per quarter note over named bars)? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the sign convention of the density change stated (later bar minus earlier bar)? [Clarity, Spec §FR-003]
- [x] CHK008 - Is the track name for an unnamed track specified? [Clarity, Edge Cases]

## Requirement Consistency

- [x] CHK009 - Is the per-track change rule consistent with the row's existing density step (same bars, sums to it)? [Consistency, Spec §FR-003]
- [x] CHK010 - Are the no-change density values consistent between the edge cases and the data model? [Consistency, data-model.md]
- [x] CHK011 - Is the attribution's use of the melody line consistent with the frozen seam metric's definition? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK012 - Can each success criterion be measured against planted notes or existing test inputs? [Measurability, Spec §SC-001..SC-004]
- [x] CHK013 - Are the planted faults named so that a test can show each is caught? [Acceptance Criteria, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are ties at the same onset across tracks and ties in density change both resolved? [Coverage, Edge Cases]
- [x] CHK015 - Is the case "attributed notes do not reproduce the reported jump" covered with a defined outcome instead of a guess? [Edge Case, Spec §FR-002]

## Non-Functional, Dependencies and Assumptions

- [x] CHK016 - Is the rule that existing record and row fields keep their values stated and measurable? [Non-Functional, Spec §FR-005, §SC-003]
- [x] CHK017 - Is the offline, no-provider, no-file rule stated? [Non-Functional, Spec §FR-006]
- [x] CHK018 - Is the assumption about the export's track order documented? [Assumption, Spec §Assumptions]
- [x] CHK019 - Is the out-of-scope studio panel named as a proposed split? [Scope, Spec §Assumptions]
