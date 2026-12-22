# Stored Data Requirements Quality Checklist: Stored song request keeps all fields

**Purpose**: Validate the MG-3846 requirements (stored-data compatibility, replay, planted drops) before implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met, not that the code is done.

## Requirement Completeness

- [ ] CHK001 - Is each of the three fields (end tempo, section tension, chord snap) given its own store and read requirement? [Completeness, Spec §FR-001..FR-003]
- [ ] CHK002 - Is the scope of "chord snap" (which roles, which values) stated? [Completeness, Spec §FR-003, Clarifications]
- [ ] CHK003 - Are the routes that store a request (package, reproducibility manifest) named? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK004 - Is "replays byte-identically" defined as equal MIDI bytes of the recomposed song? [Clarity, Spec §US1, SC-001]
- [ ] CHK005 - Is "as before" for old requests defined against a concrete reference text? [Clarity, Spec §FR-004, Clarifications]
- [ ] CHK006 - Is "a planted drop is caught" defined per field, with what counts as caught? [Clarity, Spec §FR-006, US1 scenario 3]

## Requirement Consistency

- [ ] CHK007 - Is writing only-when-set consistent with storing an explicit chord snap of 0? [Consistency, Spec §Edge Cases, Clarifications]
- [ ] CHK008 - Do the success criteria agree with the byte-identity requirement for unused fields (no golden changes)? [Consistency, Spec §SC-003, FR-004]

## Acceptance Criteria Quality

- [ ] CHK009 - Does each success criterion state a count that can be checked? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are partial tensions, an end tempo equal to the start tempo and a wrong-typed stored value covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 - Are fields still not stored (other engine parameters, final-chorus lift, recipe roles) explicitly out of scope? [Coverage, Spec §Assumptions, Edge Cases]

## Dependencies and Assumptions

- [ ] CHK012 - Is the no-version-bump assumption justified by optional, only-when-set fields? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
