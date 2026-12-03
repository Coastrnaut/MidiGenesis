# Genre Presets Requirements Checklist: MG-635 Genre presets

**Purpose**: Reviewer audit of requirement quality for the five genre presets (fixtures, sources, rights, regression)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership**: Reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does
not mean implementation is complete. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all profile fields each new preset must define listed explicitly? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the gate configuration used for fixtures (declared registers from the plan) specified? [Completeness, Spec §FR-006]
- [x] CHK003 - Are the fixture constraints (tempo band, metre, key, engines) stated as checkable conditions? [Completeness, Spec §FR-006]
- [x] CHK004 - Is the location and naming of each fixture defined? [Completeness, Spec §US2]
- [ ] CHK005 - Are the source-registration fields (locator, method, limits, hypothesis, test) required for each new source? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK006 - Is "calibrated band" defined with seeds, widening margin and clamping? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK007 - Is "cite sources" defined so that each convention maps to a locator or a general-practice label? [Clarity, Spec §FR-003]
- [x] CHK008 - Is "no artist imitation" tied to a concrete word list and to both profile text and fixtures? [Clarity, Spec §FR-008]
- [x] CHK009 - Is the meaning of the lofi/hip-hop id (one preset, not general hip-hop) stated? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK010 - Are the preset count statements (57) consistent across FR-001, FR-010 and SC-005? [Consistency]
- [x] CHK011 - Do swing statements in the research decisions agree with the groove choices in the data model? [Consistency, research.md D2]
- [x] CHK012 - Is the unchanged-history rule for the 52 profiles and 10 weight profiles consistent across spec and contract? [Consistency, Spec §FR-001, §FR-005]

## Acceptance Criteria Quality

- [x] CHK013 - Is each success criterion stated as a count or ratio that can be measured without listening? [Measurability, Spec §SC-001..SC-006]
- [x] CHK014 - Does SC-001 bind lint errors to zero and gate pass to all five fixtures? [Acceptance Criteria, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are failure reports for a failing fixture (which fixture, which reasons) specified? [Exception Flow, Spec §Edge Cases]
- [x] CHK016 - Is behaviour for a band metric that is unknown for a song defined? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the unknown-preset error path preserved explicitly? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Is the descriptor distinctness rule (>= 4 of 12) required for the new profiles? [Coverage, Spec §FR-009]

## Non-Functional Requirements

- [x] CHK019 - Is the no-network/Qt-free constraint for the new data and check stated? [Non-Functional, Plan §Constitution Check]
- [x] CHK020 - Is a time bound for composing each preset stated? [Non-Functional, Plan §Technical Context]
- [x] CHK021 - Is persistence impact (no format change, no migration) stated? [Durability, Plan §Data migration]
- [ ] CHK022 - Are privacy constraints (no personal data, no key material) irrelevant and stated as such? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK023 - Is the MG-634 predecessor divergence documented with its consequence? [Dependency, Spec §Background]
- [x] CHK024 - Is the assumption that calibration uses synthetic preset output (not a corpus) stated with its limit? [Assumption, Spec §Assumptions]
- [x] CHK025 - Are the limits of web-only sources (lab page for trap beat conventions) recorded? [Assumption, research.md D1]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
