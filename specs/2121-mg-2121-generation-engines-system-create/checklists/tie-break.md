# Tie-break Requirements Quality Checklist: Documented tie-break for equal-cost melody routes

**Purpose**: Validate the requirements for the tie-break rule and the exact anchored route before implementation
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the tie-break rule stated as one complete ordering (which line wins among any number of equal-cost lines)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the place where the rule is documented for users named? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are requirements stated for both kinds of anchor move (pitch and time)? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the default noise value and its effect on existing output specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "routes score equally" defined (exact equality, at which noise)? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "the phrase changes" made measurable (which notes must differ)? [Clarity, Spec §SC-003]
- [ ] CHK007 - Is the allowed noise range and its clamping stated? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 - Is the byte-identity promise (FR-003) consistent with the rule (FR-001) for the candidate lists existing callers build? [Consistency, Spec §FR-001, §FR-003]
- [ ] CHK009 - Do the two solve passes of the anchored melody use the same noise per the clarifications and FR-004? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK010 - Can "independent of listing order" be objectively verified (orders tried named)? [Measurability, Spec §SC-001]
- [ ] CHK011 - Is the failure the test must catch (listing order or random draw) written into a requirement? [Acceptance Criteria, Spec §FR-006]
- [ ] CHK012 - Is the CTest name stated exactly as in the ledger acceptance? [Traceability, Spec §FR-006]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are single-candidate cells, duplicate candidates and descending lists addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the no-line-exists case (error unchanged) addressed? [Exception Flow, Spec §Edge Cases]
- [ ] CHK015 - Is determinism across seeds for the exact route stated as a requirement? [Coverage, Spec §US2 scenario 1, §SC-002]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK016 - Are the Qt-free core and no-surface-change constraints stated? [Non-Functional, Spec §FR-007]
- [ ] CHK017 - Is the dependency on the unrecorded MG-1537 documented with a divergence note? [Dependency, Spec §Dependencies]
- [ ] CHK018 - Is the scope assumption ("the generator" = exact search and anchored melody) stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the checklist state; it does not change the markers.
