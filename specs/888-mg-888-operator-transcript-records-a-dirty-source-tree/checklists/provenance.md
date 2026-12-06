# Provenance Requirements Quality Checklist: MG-888 operator transcript on a dirty tree

**Purpose**: Unit tests for the requirements of the dirty-tree transcript change (honesty of the dirty state,
backward compatibility, test independence from the working tree)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are all three dirty states (dirty, clean, unknown commit) given an explicit recorded value? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the documentation target for the new field and the suffix named? [Completeness, Spec §FR-004]
- [ ] CHK003 - Are the tests that must pass on both a clean and a dirty configure listed by name? [Completeness, Spec §US2]

## Requirement Clarity

- [ ] CHK004 - Is "dirty" defined by an observable criterion (the build's `-dirty` suffix) rather than by intent? [Clarity, Spec §FR-001]
- [ ] CHK005 - Is the exact set of accepted source commit forms stated, so "any other form" is decidable? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK006 - Do the Clarifications (optional field) and SC-003 (old transcripts verify) agree with FR-003? [Consistency]
- [ ] CHK007 - Is the replay behaviour in the Edge Cases consistent with the replay clarification (full commit compared)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001..SC-003 countable (test count, share of headers, count of old transcripts)? [Measurability, Spec §SC]
- [ ] CHK009 - Does each user story name an independent test? [Acceptance Criteria, Spec §US1-US2]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Is the negative case (a malformed source commit) specified with its expected outcome? [Coverage, Spec §US1 scenario 3]
- [ ] CHK011 - Is the unknown-commit case specified so it is never reported as clean? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is independence of the tests from the real working tree stated as a requirement, not only an assumption? [Coverage, Spec §FR-005]

## Non-Functional / Honesty

- [ ] CHK013 - Is the no-silent-default rule for the dirty state stated (no normalisation, no default to false)? [Honesty, Spec §FR-006]
- [ ] CHK014 - Is the offline / no-provider character of the change implied or stated? [Assumption]

## Dependencies & Assumptions

- [ ] CHK015 - Is the dependency on the unchanged build stamp (MG-645) recorded as an assumption? [Assumption, Spec §Assumptions]
- [ ] CHK016 - Is the effect on MG-740's replay test (a pending feature of another slot) recorded in the plan? [Dependency, Plan §Design 5]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
