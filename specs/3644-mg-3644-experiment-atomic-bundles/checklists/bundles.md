# Bundles Requirements Quality Checklist: MG-3644

**Purpose**: Unit tests for the requirements of atomic bundles, final-state overlap, decision-171 refusal changes,
lane replace and the acceptance guards
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.
Reviewed by the feature agent at the lead's request (CLAUDE.md: every item evaluated before analyze).

## Requirement Completeness

- [x] CHK001 - Is the maximum number of edits per choice and the part size stated with numbers? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the order in which edits are grouped into parts defined? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is every changed refusal listed with its before and after behaviour? [Completeness, Spec §FR-012]
- [x] CHK004 - Are the checks that must stay unchanged listed explicitly? [Completeness, Spec §FR-013]
- [x] CHK005 - Are the lane replace file format, its limits and its pinning defined? [Completeness, Spec §FR-007, §FR-008, data-model.md]
- [x] CHK006 - Are the refusal codes of the new chart command documented? [Completeness, contracts/chart-replace.md]
- [x] CHK007 - Is it specified which rows must run the acceptance guards and which guard switches are used? [Completeness, Spec §FR-009, §Clarifications]

## Requirement Clarity

- [x] CHK008 - Is "overlap on the final state" defined (same lane, same pitch, later start before earlier release)? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is "no partial state" defined in observable terms (no output, no cached step, no recommendation, no credit, parent bytes unchanged)? [Clarity, Spec §FR-005]
- [x] CHK010 - Is it clear how edits are named in an overlap refusal (bundle positions with part, lane, pitch, ticks)? [Clarity, Spec §FR-004]
- [x] CHK011 - Is the treatment of notes crossing section boundaries in a lane replace unambiguous? [Clarity, Spec §FR-006, §Clarifications]

## Requirement Consistency

- [x] CHK012 - Do the credit rules (one row, one credit) agree between FR-002, FR-014 and the replace entry contract? [Consistency]
- [x] CHK013 - Is drum pitch fixity consistent between the edge cases and FR-013 (index edits only)? [Consistency, Spec §Edge Cases, §FR-013]
- [x] CHK014 - Does the batch cap (4 batches x 50) agree between FR-007, the user story and the replace entry contract? [Consistency]

## Acceptance Criteria Quality

- [x] CHK015 - Are success criteria countable (rows, parts, named edits, zero outputs and credits)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK016 - Does each P1 story have Given/When/Then scenarios? [Acceptance Criteria, Spec §User Stories]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are failure and recovery requirements defined for a failing later part or lane? [Coverage, Spec §FR-005, Story 2]
- [x] CHK018 - Are boundary sizes (512, 513, 4096, 4097) addressed? [Edge Case, Spec §Edge Cases, Story 1]
- [x] CHK019 - Is the stale or tampered replace file covered? [Edge Case, Spec §Story 4]
- [x] CHK020 - Is an emptied section of a replaced lane covered? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Is an unchanged lane replace covered (identical bytes, no gain)? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK022 - Are Qt-free core and stable ordering stated as requirements? [Non-Functional, Spec §FR-015]
- [x] CHK023 - Is the use of private charts excluded and the dev fixture named? [Assumption, Spec §Assumptions]
- [x] CHK024 - Is the time budget behaviour for large or replaced choices stated? [Non-Functional, Spec §Clarifications]
- [x] CHK025 - Is the unchanged C++ lifecycle controller scope stated as an assumption? [Assumption, Spec §Assumptions]

## Notes

- CHK013 and CHK020 failed at first review; the spec's edge cases and FR-013 were fixed before ticking.
