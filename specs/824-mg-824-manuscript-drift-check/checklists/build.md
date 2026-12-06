# Build Requirements Checklist: Manuscript drift check (MG-824)

**Purpose**: Unit tests for the requirements writing of the drift check (R6-083 domain set: build)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met, not that code is done. Evaluated by
the feature agent on request of the lead brief (autonomous); gaps were fixed in spec.md and data-model.md first.

## Requirement Completeness

- [x] CHK001 Is the command name, its two options and both defaults specified? [Completeness, Spec §FR-001, contracts/drift-cli.md]
- [x] CHK002 Is the marker syntax for table regions (opening and closing) specified exactly? [Completeness, Spec §FR-002]
- [x] CHK003 Is the marker syntax for inline numbers and the accepted value tokens specified? [Completeness, Spec §FR-003]
- [x] CHK004 Is the source of rendered inline values (numbers.md in the tables folder) named? [Completeness, Spec §FR-003]
- [x] CHK005 Is the start and end of a results section defined, including the no-closing-marker case? [Completeness, Spec §FR-004, Edge Cases]
- [x] CHK006 Are all drift item kinds and their fields listed? [Completeness, Spec §Key Entities, data-model.md]
- [x] CHK007 Is the report schema id named? [Completeness, data-model.md]
- [x] CHK008 Is the content of the committed golden report (detections, false alarms, misplaced) defined? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK009 Is "normalised" for table comparison defined (LF line endings, trailing spaces removed)? [Clarity, Spec §FR-002]
- [x] CHK010 Is "numeral" defined so that numerals in HTML comments and outside results sections are excluded? [Clarity, Spec §FR-004, Edge Cases]
- [x] CHK011 Is coverage defined as a ratio with a numerator, a denominator, a zero case and a rounding rule? [Clarity, Spec §FR-005]
- [x] CHK012 Is "the right place" for a planted edit defined as manuscript line plus marker id (or unmarked)? [Clarity, Spec §US2-1, SC-001]
- [x] CHK013 Are the 8 edit classes and 4 benign classes each named? [Clarity, Spec §US2]
- [x] CHK014 Is "seeded position" defined, including the case of fewer candidate places than 40? [Clarity, Spec §Assumptions, plan Test design]

## Requirement Consistency

- [x] CHK015 Do exit codes agree between spec, contract and the stories (0 clean and drift, 2 usage, 3 missing)? [Consistency, Spec §FR-006, US3-3]
- [x] CHK016 Does the real-manuscript behaviour (clean, coverage 0, warning) agree between Clarifications, US3-2 and SC-003? [Consistency]
- [x] CHK017 Is the read-only rule for the manuscript stated consistently (FR-001, FR-008, SC-004, US1-3)? [Consistency]
- [x] CHK018 Do the plan's fixture placement (copy in a temporary folder) and the divergence note agree? [Consistency, Spec §Divergence note, plan]

## Acceptance Criteria Quality

- [x] CHK019 Are success criteria quantified (100% of 320 edits, 0 of 160 benign alarms, 0 bytes changed, under 60 s)? [Measurability, Spec §SC-001..005]
- [x] CHK020 Does every user story name its independent ctest? [Measurability, Spec §US1..US3]
- [x] CHK021 Is reproducibility of the planted study tied to a committed golden file? [Measurability, Spec §US2-3, FR-007]

## Scenario and Edge Case Coverage

- [x] CHK022 Are error paths (missing manuscript, tables folder, referenced fragment or number, bad arguments) specified? [Coverage, Spec §FR-006, US3-3]
- [x] CHK023 Are the unclosed region, duplicate paste, numerals outside results and numerals in comments addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK024 Is CRLF and trailing-space tolerance stated as an acceptance scenario? [Edge Case, Spec §US1-2]

## Non-Functional, Dependencies and Assumptions

- [x] CHK025 Are offline, 0 USD and no-provider rules stated, with mocks not counted as real models? [Non-Functional, Spec §FR-008, Clarifications Q4]
- [x] CHK026 Is the dependency on MG-821 fragments and on MG-826 for the release wiring stated? [Dependency, Spec §Assumptions]
- [x] CHK027 Is the pre-build boundary (no markers in the real manuscript yet, fixtures synthetic and labelled) stated? [Assumption, Spec §Divergence note]
- [x] CHK028 Are the product-facing test names and the command treated as requirements, not implementation details? [Traceability, requirements.md Notes]

## Notes

- Fixed before ticking: CHK011 (rounding rule added to FR-005 and data-model.md), CHK019 (SC-005 runtime bound, taken
  from the plan's performance goal).
- `/speckit-implement` reads this state; it does not change the markers.
