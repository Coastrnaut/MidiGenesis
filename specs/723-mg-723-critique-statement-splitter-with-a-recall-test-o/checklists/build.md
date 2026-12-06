# Build Requirements Checklist: Critique statement splitter

**Purpose**: Unit tests for the MG-723 requirements (splitting rules, parts, test data access, real-text recall,
determinism, Qt-free boundary)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met.

## Requirement Completeness

- [x] CHK001 - Are all parts of a statement enumerated with their value sets (number, precision, metric, locator, direction, hedge, fact ids, checkable, reason)? [Completeness, Spec §FR-003]
- [x] CHK002 - Are the input text kinds named (critic findings, provider commentary, S5a findings, critic-diff expected claims, specialist turns)? [Completeness, Spec Input]
- [x] CHK003 - Is the output file of the real-text recall and its fields specified? [Completeness, Spec §FR-008, data-model]
- [x] CHK004 - Is the alias source and its consistency with the frozen template list specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "precision" defined as a formula from the written number, including percents? [Clarity, Spec §FR-003, Edge Cases]
- [x] CHK006 - Is "matched" in the real-text recall defined (metric or value within precision)? [Clarity, Spec Assumptions]
- [x] CHK007 - Are the conditions for splitting a clause list defined, not left to judgement? [Clarity, Spec §FR-002]
- [x] CHK008 - Is the "language" rule quantified (threshold of non-ASCII letters)? [Clarity, Spec Edge Cases, plan D6]

## Requirement Consistency

- [x] CHK009 - Do the direction values agree between FR-003, the data model and the validation set's stated directions (above/below)? [Consistency]
- [x] CHK010 - Is "the splitter does not decide support" consistent across FR-005, the contract and US1? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001/SC-002 countable (600 statements, 24 paragraphs)? [Measurability, Spec §SC-001]
- [x] CHK012 - Is the skip behaviour for absent recorded sources distinguishable from a pass with a measured recall? [Measurability, Spec US2 scenario 2]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are manifest-mismatch refusals specified for both the validation set and the stored items? [Exception Flow, Spec US1 s4, US2 s3]
- [x] CHK014 - Are decimals, ranges, ids, abbreviations and empty input covered as non-boundaries? [Edge Case, Spec Edge Cases]
- [x] CHK015 - Is the treatment of unrecognised metric phrases specified? [Edge Case, Spec Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK016 - Are Qt-free, offline and deterministic constraints stated? [Non-Functional, Spec §FR-001, §FR-009]
- [x] CHK017 - Is the dependency on MG-701 being on main before implement stated? [Dependency, Spec Assumptions]
- [x] CHK018 - Is the privacy rule for stored critiques stated (no reply text copied into committed outputs)? [Gap]
- [x] CHK019 - Are the evidence logs named (core test logs, recall report)? [Completeness, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
