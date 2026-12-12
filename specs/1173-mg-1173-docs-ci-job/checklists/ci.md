# Docs CI Checklist: Docs CI job

**Purpose**: Unit tests for the requirements of the docs CI job (separation, independence, inputs, references,
budgets, messages)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all checks the required docs job runs listed, in order? [Completeness, Spec §FR-001..FR-006]
- [x] CHK002 - Is the full independence scan list (which product files are read) stated? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are all five planted fixtures named with the check each must fail? [Completeness, Spec §FR-007]
- [x] CHK004 - Are the job's triggers stated, including product-file changes that must still run the independence check? [Completeness, Spec §Clarifications, Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "refers to the manual" defined by plain rules a reader can apply without regular expressions? [Clarity, Spec §FR-006]
- [x] CHK006 - Is "internal reference" defined (page, anchor, record id) and separated from external links? [Clarity, Spec §FR-004]
- [x] CHK007 - Is each budget given as a number with its record count and unit? [Clarity, Spec §FR-008]
- [x] CHK008 - Is what "over budget" does to the job result stated without ambiguity? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK009 - Is the allowed mention of `manual/**` in product workflows consistent with FR-006's "names" rule? [Consistency, Spec §FR-006]
- [x] CHK010 - Is "required only for manual changes" consistent between FR-010, the clarifications and the edge cases? [Consistency]
- [x] CHK011 - Do the inputs the docs job reads (ledgers, specs) agree with the "never writes the ledgers" rule and MG-1175's read-only views? [Consistency, Spec §FR-005, FR-009]

## Acceptance Criteria Quality

- [x] CHK012 - Can SC-003 (0 product references) be measured by a named check rather than by review? [Measurability, Spec §SC-003]
- [x] CHK013 - Is SC-005 (product CI unchanged) measurable with a stated comparison? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are lookalike words in product files addressed so the rule has no false findings today? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the behaviour defined when the external link audit fails or the network is down? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Is the behaviour defined for a change touching no documentation file? [Coverage, Spec §Edge Cases]

## Privacy, Security and Dependencies

- [x] CHK017 - Are the always-refused inputs (out/, .claude/, holdout, credentials) stated as refused even when listed? [Coverage, Spec §FR-005]
- [x] CHK018 - Is the format of every failure message stated (check, file, line or record id, plain message)? [Clarity, Spec §FR-011]
- [x] CHK019 - Are the dependencies on MG-1171 and MG-1172 and the later additions by MG-1174 and MG-1175 stated, with the parked start? [Dependency, Spec §Assumptions]

## Notes

- Review is a separate step after generation; `/speckit-implement` reads these markers but does not change them.
