# Requirements Quality Checklist: Diversity search screens against approved references

**Purpose**: Reviewer check of the search screen requirements (reference set, flag and exclude, unchanged output
without references, validation, CLI errors, determinism) before implementation.
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 - Is "the project's approved reference set" defined, including which provenance values count as approved? [Completeness, Spec §Clarifications, §Assumptions]
- [ ] CHK002 - Are both policies (flag, exclude) and the default defined? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are all fields of the reference screen result listed? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is it stated which final-set figures change after exclusion? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "flagged" defined by one rule shared with the screen command? [Clarity, Spec §FR-002, §Clarifications]
- [ ] CHK006 - Is the moment of screening (final set only) stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 - Are "unchanged without references" (FR-005) and the optional result field consistent? [Consistency]
- [ ] CHK008 - Do the CLI error classes match those of the screen command for manifest errors? [Consistency, Spec §User Story 3]

## Acceptance Criteria Quality

- [ ] CHK009 - Does each ledger row map to a scenario with its pass fixture and planted failure (empty reference list; refusing to run without references)? [Acceptance Criteria, Spec §User Stories 1-2]
- [ ] CHK010 - Are the success criteria countable (at least one flagged, none flagged, no flagged id kept, goldens unchanged)? [Measurability, Spec §SC-001..004]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Is the negative control (an unrelated reference flags nothing) specified? [Coverage, Spec §User Story 1]
- [ ] CHK012 - Is the case "exclude removes every candidate" covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is validation before the search (no candidate generated on a bad reference set) stated? [Exception Flow, Spec §FR-006]
- [ ] CHK014 - Are bad policy values and a policy without references covered? [Exception Flow, Spec §User Story 3]

## Non-Functional and Assumptions

- [ ] CHK015 - Are offline, determinism and Qt-free engine stated? [Non-Functional, Spec §FR-008]
- [ ] CHK016 - Is "screening does not steer the search" recorded as a scope boundary? [Assumption, Spec §Assumptions]
- [ ] CHK017 - Is the fixture rule (synthetic or project-owned) stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
