# Attribution Requirements Checklist: Seam row attribution (MG-3356)

**Purpose**: Requirements-quality review of the track attribution, the density track, the audition bars and the unchanged-fields rule
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are the from and to tracks defined for every row with a known pitch jump? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all three attribution status values and the condition for each defined? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the density track defined together with its signed change and its null rule? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are both audition bars defined, including the first-bar case? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "the last melody note before" tied to a stated window and melody rule rather than left open? [Clarity, Clarifications]
- [ ] CHK006 - Is "changed most" quantified (absolute per-track change of onsets per quarter note over named bars)? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is the sign convention of the density change stated (later bar minus earlier bar)? [Clarity, Spec §FR-003]
- [ ] CHK008 - Is the track name for an unnamed track specified? [Clarity, Edge Cases]

## Requirement Consistency

- [ ] CHK009 - Is the per-track change rule consistent with the row's existing density step (same bars, sums to it)? [Consistency, Spec §FR-003]
- [ ] CHK010 - Are the no-change density values consistent between the edge cases and the data model? [Consistency, data-model.md]
- [ ] CHK011 - Is the attribution's use of the melody line consistent with the frozen seam metric's definition? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK012 - Can each success criterion be measured against planted notes or existing test inputs? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK013 - Are the planted faults named so that a test can show each is caught? [Acceptance Criteria, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are ties at the same onset across tracks and ties in density change both resolved? [Coverage, Edge Cases]
- [ ] CHK015 - Is the case "attributed notes do not reproduce the reported jump" covered with a defined outcome instead of a guess? [Edge Case, Spec §FR-002]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK016 - Is the rule that existing record and row fields keep their values stated and measurable? [Non-Functional, Spec §FR-005, §SC-003]
- [ ] CHK017 - Is the offline, no-provider, no-file rule stated? [Non-Functional, Spec §FR-006]
- [ ] CHK018 - Is the assumption about the export's track order documented? [Assumption, Spec §Assumptions]
- [ ] CHK019 - Is the out-of-scope studio panel named as a proposed split? [Scope, Spec §Assumptions]
