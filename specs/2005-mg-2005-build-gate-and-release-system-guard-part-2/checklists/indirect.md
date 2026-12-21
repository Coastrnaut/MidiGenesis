# Indirect dependency checklist: requirements quality

**Purpose**: Check that the indirect rule, its exceptions and its output are fully and clearly required
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Completeness

- [x] CHK001 Is it defined through which files a chain may run? [Completeness, Spec §FR-001]
- [x] CHK002 Are the parts of a finding listed? [Completeness, Spec §FR-002]
- [x] CHK003 Is it defined what happens to includes that name no file of the repository? [Completeness, Spec §Edge Cases]

## Clarity

- [x] CHK004 Is the number of findings for one forbidden include defined? [Clarity, Spec §FR-002]
- [x] CHK005 Is the effect of an approved exception on the result stated without doubt? [Clarity, Spec §FR-005]
- [x] CHK006 Is it stated which link forms are seen and which are not? [Clarity, Spec §FR-003, §Assumptions]

## Consistency

- [x] CHK007 Do the exception rule and "none is added to an allow-list" agree? [Consistency, Spec §US1-4, §FR-004, §FR-005]
- [x] CHK008 Do spec and contract use the same content for findings and notes? [Consistency, Spec §FR-002, §FR-005, contracts/]

## Measurability and coverage

- [x] CHK009 Can each success criterion be decided by a test or a written record? [Measurability, Spec §SC-001..SC-004]
- [x] CHK010 Are cycles, comments and conditional includes covered? [Coverage, Spec §Edge Cases, §FR-006]
- [x] CHK011 Does each user story have Given/When/Then scenarios, a passing case included? [Coverage, Spec §US1..US3]
- [x] CHK012 Is it stated that the check sends nothing and starts nothing? [Privacy, Spec §Assumptions]

## Review 2026-12-21

Each item was read against spec.md and the contract before the analysis.

- CHK001: FR-001; "any number of them" was added in this review.
- CHK002: FR-002 lists five parts.
- CHK003: edge case: judged by name, not followed.
- CHK004: one per rule, shortest chain, first path; from the clarifications.
- CHK005: notes never change the result (FR-005).
- CHK006: FR-003 names the forms; the assumption names what the configure-time guard covers instead.
- CHK007: the exceptions are the ones that exist; the feature adds none and prints what they let in.
- CHK008: same parts; the contract gives the line form.
- CHK009: SC-001, SC-002, SC-004 by tests, SC-003 by the record in quickstart.md.
- CHK010: edge cases and FR-006.
- CHK011: US1 has 4, US2 and US3 have 2 each; the passing cases are US1-3 and US3-1. US2's passing case is the present repository (US1-4).
- CHK012: last assumption.
