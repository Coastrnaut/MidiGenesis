# Requirements Quality Checklist: MG-883 pinned-run identifiers

**Purpose**: Unit tests for the MG-883 requirements (completeness, clarity, consistency, coverage) before implement
**Created**: 2026-12-06
**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is the set of runs the new rule applies to stated (project, seed and clock all given)? [Completeness, Spec §Clarifications, FR-001]
- [ ] CHK002 Is the behaviour for runs outside that set stated (unpinned, seed only, in-memory songs)? [Completeness, Spec §Edge Cases]
- [ ] CHK003 Is the "pinned run ordinal" defined precisely enough to compute (which records, which time comparison)? [Clarity, Spec §Key Entities]
- [ ] CHK004 Is the error behaviour defined when the ordinal cannot be read from the store (no silent fallback)? [Gap, Plan §Design 3]
- [ ] CHK005 Is the documentation change (README note and change note) named? [Completeness, Spec FR-007]

## Requirement Clarity and Consistency

- [ ] CHK006 Does "event ids" in the MG-883 entry agree with the spec's statement that every minted identifier may differ in a repeated run? [Consistency, Spec §Assumptions, FR-005]
- [ ] CHK007 Is "byte-identical first runs" (FR-003) consistent with the derivation returning the unchanged seed for ordinal 0? [Consistency, Plan §Design 1]
- [ ] CHK008 Is the Qt-free placement of the derivation stated as a requirement, not left to the plan? [Clarity, Spec FR-004]

## Acceptance Criteria Quality

- [ ] CHK009 Does each user story have Given/When/Then scenarios and a named independent test? [Acceptance, Spec §User Stories]
- [ ] CHK010 Is the anchored ctest line with exactly the three test names given? [Measurability, Spec SC-004]
- [ ] CHK011 Are the success criteria countable (0 constraint failures, 100% identity, 0 changed golden bytes)? [Measurability, Spec SC-001..003]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is the resume flow (stop after plan, resume to generate) specified with its expected result (same draft content hash as a straight run)? [Coverage, Spec US2, FR-006]
- [ ] CHK013 Are runs at a different clock on the same project addressed (no collision by the timestamp part)? [Edge Case, Spec §Clarifications]
- [ ] CHK014 Is the assumption that every committed write appends an event at the run's clock stated and checked by a test? [Assumption, Spec §Assumptions]

## Non-Functional and Dependencies

- [ ] CHK015 Is the cost of reading the ordinal bounded or estimated? [Non-Functional, Plan §Technical Context]
- [ ] CHK016 Are dependencies (MG-696 resume, existing studio goldens, MG-740 replays of fresh projects) named? [Dependency, Spec §Input, Research R2]
- [ ] CHK017 Is it stated that no provider is contacted and nothing changes offline behaviour? [Non-Functional, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
