# Backup Safety Requirements Checklist: MG-4084

**Purpose**: Validate that the requirements for manifest limits, the read-back, the scheduler's wait, the space rule,
failure cleanup and the tests with plants are complete, clear and consistent before implementation
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are both limits (written 64 MiB, folder reading 256 MiB) and the archive's limit stated with their values and users? [Completeness, Spec §FR-001, §FR-009]
- [x] CHK002 - Is the exact person-visible text for a left-out history description given, and where it appears (CLI, status)? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the refusal code and message for a manifest too large even without history specified? [Completeness, Spec §FR-003]
- [x] CHK004 - Is it specified which reading step the read-back uses and what "equal" means? [Completeness, Spec §FR-004]
- [x] CHK005 - Are the start, length and clearing of the scheduler's wait specified? [Completeness, Spec §FR-005]
- [x] CHK006 - Is the unreadable-folder name rule defined with the name form it parses? [Completeness, Spec §FR-006, Contract]
- [x] CHK007 - Is the status wording for unreadable folders with their size given? [Completeness, Spec §FR-008, US2 AS4]

## Requirement Clarity

- [x] CHK008 - Is "larger than readers accept" defined as a byte count with an inclusive or exclusive boundary? [Clarity, Edge Cases]
- [x] CHK009 - Is "before the database is copied" defined (estimate from the live song, no folder created)? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK010 - Is "raised together" defined for the file and JSON limits, including the element count? [Clarity, Spec §FR-009, research.md D2]

## Requirement Consistency

- [x] CHK011 - Are the user stories, FRs and the contract consistent on 64 MiB for writing and 256 MiB for reading? [Consistency]
- [x] CHK012 - Is the manual/named backup exemption from the wait consistent between Edge Cases, Clarifications and FR-005? [Consistency]
- [x] CHK013 - Do the space rule (FR-007) and the status bytes (FR-008) agree on which bytes are counted where? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are failure paths covered for each backup step (copy, manifest write, read-back) with staging removal? [Coverage, Spec §FR-003, §FR-004, US4]
- [x] CHK015 - Is a process ended during the copy covered, with what is left and how it is listed? [Coverage, US4 AS1]
- [x] CHK016 - Is a full disk covered, with the expected code and folder state? [Coverage, US4 AS2]
- [x] CHK017 - Are unreadable folders without a time in their name covered? [Edge Case]
- [x] CHK018 - Is a manifest over 256 MiB covered? [Edge Case, US3 AS3]
- [x] CHK019 - Is compatibility with older programs reading new backups covered? [Coverage, Edge Cases]

## Acceptance Criteria and Evidence

- [x] CHK020 - Does every acceptance sentence (AC-1, AC-1b, AC-1c, AC-2) map to a success criterion with a number? [Measurability, SC-001..006]
- [x] CHK021 - Is each test paired with a named plant that must turn it red? [Measurability, Contract Tests]
- [x] CHK022 - Is the place where the plants' red logs are kept named? [Traceability, Gap]
- [x] CHK023 - Are the CTest names of the new tests stated (product-facing test names)? [Traceability, Plan]

## Non-Functional, Privacy and Constraints

- [x] CHK024 - Is it stated that messages carry no absolute paths? [Privacy, Gap]
- [x] CHK025 - Is the Qt-free, offline core constraint stated for the changed code? [Constraint, Plan]
- [x] CHK026 - Is the cost of the extra read-back and the estimate bounded or stated? [Performance, Plan]
- [x] CHK027 - Are the test-only request fields marked test only, with defaults that leave product behaviour unchanged? [Clarity, Spec §FR-011, data-model.md]

## Dependencies and Assumptions

- [x] CHK028 - Is the computed (not measured) size model stated as an assumption? [Assumption]
- [x] CHK029 - Is the padded-manifest stand-in for a real 64-256 MiB manifest justified? [Assumption]
- [x] CHK030 - Is the statement that the GUI needs no change justified by where the wait lives? [Assumption, Plan]
