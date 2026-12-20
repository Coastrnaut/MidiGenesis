# Metric Catalogue Requirements Checklist: relative octave-band metrics (MG-1485)

**Purpose**: Unit tests for the requirements of the two new catalogue ids (formula, invariance claim, identity, scope)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are formula, units, normalization and unknown rule stated for each new id? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is the reference pitch L defined (which notes, whole song or per section)? [Completeness, Spec §Clarifications]
- [ ] CHK003 Is the exclusion of drum and percussion lanes stated, including how a drum lane is recognized? [Completeness, Spec §Edge Cases]
- [ ] CHK004 Are the relation cells of the new ids other than transpose specified? [Completeness, Spec §FR-004]
- [ ] CHK005 Is the registry family, order and source text of the new ids specified? [Completeness, Spec §Clarifications, Contract]

## Requirement Clarity

- [ ] CHK006 Is the invariance scope "within range, pitched lanes" defined so a reader knows when it does not hold? [Clarity, Spec §FR-004, §Edge Cases]
- [ ] CHK007 Is "byte-equal" defined (which fields of a value are compared)? [Clarity, Spec §US2]
- [ ] CHK008 Is the clipping behaviour of the transposition in the metamorphic test defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK009 Do the new ids' constructions match the old ids' formulas except for the band origin? [Consistency, Spec §FR-001, §FR-002, Plan §Summary]
- [ ] CHK010 Is the "doubt" status of the old ids kept consistent with the ruling (unchanged, not settled)? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK011 Is the metamorphic case count measurable (transposes x fixtures) with named fixtures? [Measurability, Spec §SC-002]
- [ ] CHK012 Is the identity criterion measurable (0 changed rows against a named base recording)? [Measurability, Spec §SC-003, §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are the zero-input cases (no pitched note, one section, drums only) covered with unknown reasons? [Coverage, Spec §US1]
- [ ] CHK014 Is the single-note song covered? [Edge Case, Spec §Edge Cases]

## Dependencies, Scope and Assumptions

- [ ] CHK015 Is CHART exclusion explicit (no CHART family, lock rule, weight profile, chart2/lock path)? [Scope, Spec §FR-003]
- [ ] CHK016 Is the capture handling (ruling 253, e43 capture, platform pins) specified, including when the branch records a new version? [Dependency, Spec §FR-009, §Clarifications]
- [ ] CHK017 Is the seam-freeze constraint (no edit of the frozen sources) stated as a requirement? [Constraint, Spec §FR-007]
- [ ] CHK018 Is the owner start and the research ruling cited as the input authority? [Traceability, Spec §Input]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
