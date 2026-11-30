# Research Quality Checklist: MG-305 Usability heuristics

**Purpose**: Unit tests for the MG-305 requirements (severity, evidence grounding, reproduction, coverage, honesty)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated
unchecked (depth Standard, audience lead reviewer).

## Requirement Completeness

- [x] CHK001 - Are all ten heuristics and all eight complex-application guidelines required to be assessed? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all finding fields (severity, heuristics, location, evidence, steps, factors, recommendation, owners) required? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the reviewed scope (main window, editors, composer docks) explicitly bounded? [Completeness, Spec §FR-009]
- [x] CHK004 - Are positive observations required to be kept separate from findings? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is the severity scale defined with its source and the meaning of 1-4? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the evidence format precise enough to be machine-checked (path:line plus identifiers)? [Clarity, Spec §FR-004]
- [x] CHK007 - Is "reproduction steps" defined with a minimum structure? [Clarity, Spec §SC-002]

## Requirement Consistency

- [x] CHK008 - Is the coverage table required to be consistent with the heuristics listed on each finding? [Consistency, Gap]
- [x] CHK009 - Are MG-305's scope boundaries consistent with the parallel MG-302 inventory (no duplicated authority)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-001..SC-004 be verified offline by the checker? [Measurability, Spec §SC-001]
- [x] CHK011 - Is the severity ordering rule unambiguous (non-increasing)? [Measurability, Spec §FR-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are platform-default behaviours (e.g. framework-provided context menus) addressed so findings are not overstated? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is a heuristic with no finding required to carry a reason? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is line-number drift addressed (reviewed revision recorded)? [Edge Case, Spec §FR-005]

## Round 3 coverage

- [x] CHK015 - Do requirements ensure findings touching durability (autosave, recovery) are captured? [Coverage, Gap]
- [x] CHK016 - Do requirements ensure keyboard access and noncolour cues in the editors are reviewed? [Coverage, Gap]
- [x] CHK017 - Do requirements ensure AI approval/consent consistency across entry points is reviewed? [Coverage, Gap]

## Evidence honesty

- [x] CHK018 - Are evaluator count, inspection mode and single-rater limitation required to be disclosed? [Clarity, Spec §FR-005]
- [x] CHK019 - Is it required that no screenshot or user observation is claimed? [Completeness, Spec §NFR-002, §US3]
- [x] CHK020 - Is owner re-rating identified as optional real validation rather than assumed? [Assumption, Spec §Assumptions]

## Notes

- Left unchecked for the lead; `/speckit-implement` reads but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spec cross-checked against the feature's checker or native tests and its research note.
