# Round-trip Requirements Quality Checklist: MGL formatter keeps override themes named with a keyword

**Purpose**: Unit tests for the MG-880 requirements (formatter, grammar, recorded counterexamples, tests)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the set of words covered defined by a single source (the lexer keyword list) rather than an enumerated copy? [Completeness, Spec §FR-002, §FR-006]
- [ ] CHK002 - Are all three properties the bug broke (P1, P2, P4) named with the outcome each must reach? [Completeness, Spec §FR-002, §SC-001]
- [ ] CHK003 - Is the treatment of recorded-product.json specified, including how it is regenerated and what it must not contain? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the required test named, with its scope and the anchored ctest line? [Completeness, Spec §FR-006, §SC-004]

## Requirement Clarity

- [ ] CHK005 - Is the canonical spelling of a keyword theme name stated unambiguously (bare word, no quoting)? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK006 - Is "equal score/document" defined so it can be decided objectively? [Clarity, Plan §Design 2]
- [ ] CHK007 - Is the count of keywords stated with the revision it applies to? [Clarity, Spec §SC-001]

## Requirement Consistency

- [ ] CHK008 - Is the "grammar change, if one is needed, is versioned" option of the ledger scope consistent with FR-003 (no grammar change)? [Consistency, Spec §FR-003]
- [ ] CHK009 - Do the edge cases for identifier-only positions agree with FR-006 and the contract? [Consistency, Spec §Edge Cases, contracts/keyword-theme.md]

## Acceptance Criteria Quality

- [ ] CHK010 - Are all success criteria measurable as counts or pass/fail outcomes? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK011 - Is byte-identity of the existing formatter goldens stated as a criterion with its evidence (the existing MGL suites)? [Acceptance Criteria, Spec §SC-003, Plan §Technical Context]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are the negative scenarios (keyword in identifier-only positions, invalid names, lowercase keyword) addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is the track-level THEME position covered as well as the override position? [Coverage, Spec §Edge Cases, contracts]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK014 - Are the Qt-free core and offline constraints stated? [Non-Functional, Spec §FR-007]
- [ ] CHK015 - Is the assumption that the parser already accepts a keyword after THEME stated and made testable? [Assumption, Spec §Assumptions]
- [ ] CHK016 - Is the dependency on the MG-734 suite (stale-entry rule) documented? [Dependency, Spec §User Story 2]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
