# Governance Disposition Requirements Checklist: MG-1004

**Purpose**: Unit tests for the requirements of the disposition table, the test-list source, oracle isolation, run
honesty, the no-retirement boundary and the MG-1005 ordering
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is done.
`/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [ ] CHK001 Are all row fields and their allowed values specified, including the allowed consumer forms? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the required order of rows in the table specified, and is an out-of-order row's treatment defined? [Gap, Spec §FR-001]
- [ ] CHK003 Are all input errors of the `dispositions` check listed with their exit code? [Completeness, Spec §FR-002]
- [ ] CHK004 Are the input errors of `run-honesty` (missing log, invalid final-line pattern) specified? [Gap, Spec §FR-006]
- [ ] CHK005 Are all four planted oracle targets and the expected outcome of each stated? [Completeness, Spec §FR-005]
- [ ] CHK006 Is the retained failure record's location and content specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK007 Is "registered governance test" defined unambiguously (name prefix vs label)? [Clarity, Spec §Clarifications]
- [ ] CHK008 Is "assertion" defined in terms of observable log lines? [Clarity, Spec §FR-006]
- [ ] CHK009 Is "pass on retry" defined with concrete markers? [Clarity, Spec §FR-006]
- [ ] CHK010 Is "shared product utility carrying a critical algorithm or constant" tied to a checkable property (a `src/` header)? [Clarity, Spec §US2]

## Requirement Consistency

- [ ] CHK011 Do the final OK lines in FR-011 match the acceptance scenarios and the summary format of US1? [Consistency, Spec §FR-011]
- [ ] CHK012 Is the mutation-group rule the same in Clarifications and Assumptions? [Consistency]
- [ ] CHK013 Is the no-retirement boundary (FR-009) consistent with the `retire-candidate` disposition value? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [ ] CHK014 Are SC-001..SC-005 measurable with counts and named outputs? [Measurability, Spec §SC]
- [ ] CHK015 Is the evidence of each test (CTest log and final line) named? [Measurability, Spec §FR-011]

## Scenario and Edge Case Coverage

- [ ] CHK016 Are zero governance tests, a non-json-v1 list and duplicate names in the list addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Is an empty runner log addressed (which findings it yields)? [Gap, Edge Case]
- [ ] CHK018 Is a log with a failed case but a correct final line addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 Is the effect on other Round 8 branches that add or rename governance tests stated (they must add or move rows)? [Gap, Dependency]

## Non-Functional Requirements

- [ ] CHK020 Are read-only, offline, no out/ or holdout and no-provider constraints stated, including that privacy, consent and resend rules are not engaged? [Completeness, Spec §FR-010]
- [ ] CHK021 Is the disposable configure confined to the build tree (never the slot or gate trees)? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK022 Is the MG-1005 later-id ordering stated with how the implementation proceeds before it and when the record may happen? [Dependency, Spec §Context]
- [ ] CHK023 Is the source of the initial dispositions (defaults and review) documented as an assumption? [Assumption, Spec §Assumptions]
