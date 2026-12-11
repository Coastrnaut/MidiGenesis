# Privacy and Leak Requirements Checklist: Payload minimisation and leak checks

**Purpose**: Unit tests for the requirements of MG-1080
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all written artefacts of the paid route listed (wire lines, result, dry-run, manifests, checkpoint, stage evidence, console)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all free-text sources entering a request listed (title, track names, section labels, brief, tool results)? [Completeness, Spec §FR-003, §US1]
- [x] CHK003 - Are the machine metadata kinds that must never be sent enumerated? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the finding kinds of the leak check enumerated? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is every length bound given in bytes for each field? [Clarity, Spec §FR-002, §Clarifications]
- [x] CHK006 - Is the order "redact, then cut" stated? [Clarity, Spec §FR-002]
- [x] CHK007 - Is the allow table's scope (which finding, why) defined? [Clarity, Spec §US2-2, §Assumptions]
- [x] CHK008 - Is "withheld" defined with its size bound and record marker? [Clarity, Spec §FR-007, §US3-2]

## Requirement Consistency

- [x] CHK009 - Are the bounds in US2-1, FR-002 and the Clarifications the same? [Consistency]
- [x] CHK010 - Is the data-category list consistent with the consent dialog's three categories? [Consistency, Spec §US1, src/qt/consent.cpp defaultDataCategories]

## Acceptance Criteria Quality

- [x] CHK011 - Is R8F39-AC06 (positive and negative) mapped to measurable criteria? [Acceptance Criteria, Spec §SC-001..003]
- [x] CHK012 - Is the number and variety of planted values stated? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK013 - Is a secret straddling the cut addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are escaped and Unicode-split forms addressed? [Edge Case, Spec §US1-3, §Edge Cases]
- [x] CHK015 - Are model replies (not only errors) covered? [Coverage, Spec §US2-3]
- [x] CHK016 - Are the studio adapters' failure messages in scope and how they are tested stated? [Coverage, Spec §Input, §Clarifications]

## Non-Functional

- [x] CHK017 - Is a time bound for long input stated with the build type? [Performance, Spec §SC-003]
- [x] CHK018 - Is it stated that findings never contain the matched value? [Privacy, Spec §FR-006]
- [x] CHK019 - Is it stated that tests use only fake values built by concatenation and no network? [Security, Spec §FR-008]

## Dependencies and Assumptions

- [x] CHK020 - Are the dependencies on MG-1031 (scanner unchanged) and MG-1078 (spy) stated? [Dependency, Spec §Input, §Assumptions]

## Notes

- Review 2026-12-10 (agent, before analyze): 20/20 met after fixes: CHK008 withheld bound 8 MiB named in FR-007;
  CHK010 tool results placed in the consent's symbolic-summary category (FR-003).

- `/speckit-implement` reads checklist state but does not modify markers.
