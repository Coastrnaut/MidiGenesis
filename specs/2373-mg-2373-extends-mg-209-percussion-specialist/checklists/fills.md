# Fills and Ranking Requirements Quality Checklist (MG-2373)

**Purpose**: Unit tests for the requirements of the fill-intent mark and the ranking assertion
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is a fill defined by an exact rule (tom hit, or a 1.5 factor over the other bars' mean)? [Completeness, Spec §Input terms]
- [x] CHK002 - Are all fields of a fill intent listed, including the rounding of the other bars' mean? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the order of fill intents specified? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the reason rule unambiguous when a bar meets both rules (toms first)? [Clarity, Spec §FR-002]
- [x] CHK005 - Is it stated that fill intents never become findings or change `playable` and the summary? [Completeness, Spec §FR-003]
- [x] CHK006 - Is the in-fill mark defined for every finding when marked (true or false), and absent when unmarked? [Completeness, Spec §FR-004, §Clarifications]

## Requirement Clarity

- [x] CHK007 - Is the command-line option name and the output key name given exactly (`--drums`, `drumReview`)? [Clarity, Spec §FR-006]
- [x] CHK008 - Is the document key naming of the marked review given exactly (`fill_intents`, `in_fill`)? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is density fit defined with its target for every range case (both bounds, one bound, none)? [Clarity, Spec §Input terms]
- [x] CHK010 - Is the score formula given with weights and rounding? [Clarity, Spec §Input terms]
- [x] CHK011 - Is the tie rule (attempt order) stated? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK012 - Is the output key name the same in the spec, the plan and the contract? [Consistency]
- [x] CHK013 - Does Story 2 avoid a fixed genre-dominance claim the formula cannot guarantee? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK014 - Are the fixture's expected fill intents and in-fill marks counted? [Measurability, Spec §SC-001]
- [x] CHK015 - Is byte identity of the unmarked output measurable on a named fixture? [Measurability, Spec §SC-002]
- [x] CHK016 - Is a minimum number of oracle-checked candidates stated, and are the planted rankings enumerated? [Measurability, Spec §SC-003, §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are one-bar sections, empty other bars, empty drum tracks, no drum track and several drum tracks addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is the command-line behaviour without the option specified? [Coverage, Spec §FR-006]

## Non-Functional, Dependencies and Assumptions

- [x] CHK019 - Are no provider, no metric, no tool and replay-unchanged stated? [Non-Functional, Spec §FR-009]
- [x] CHK020 - Is the unchanged ranking (no weight change) required? [Non-Functional, Spec §FR-008]
- [x] CHK021 - Is the assumption that the fill rule is reused (not redefined) documented? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
