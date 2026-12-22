# Preference Requirements Quality Checklist: Section-level preference (MG-2546)

**Purpose**: Unit tests for the requirements of section-level choices between takes
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are the label rules (length, line breaks, exact match, case) stated in one place? [Completeness, Spec §FR-002, §Edge Cases]
- [ ] CHK002 - Is "present in both takes" defined by where the section list comes from? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is the stored shape of a section choice and of a whole-take choice stated? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the reading of old records without a section stated? [Completeness, Spec §FR-004]
- [ ] CHK005 - Are all whole-take readers named that must stay unchanged? [Completeness, Spec §FR-005]
- [ ] CHK006 - Are section readers (list and summary) and their content specified? [Completeness, Spec §FR-006]
- [ ] CHK007 - Is reset behaviour for mixed and section-only active choices specified, including the retired count? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK008 - Is the error code for a bad or missing section given exactly? [Clarity, Spec §FR-002]
- [ ] CHK009 - Is the summary wording for a section given? [Clarity, Spec §Clarifications]
- [ ] CHK010 - Is "empty label means whole take" stated unambiguously? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK011 - Do the acceptance scenarios, FR-005 and SC-001 agree that whole-take readers never see section choices? [Consistency]
- [ ] CHK012 - Is the reset record shape consistent with MG-504 (no new field) across spec and data model? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK013 - Are the fixture counts (section choices per section, whole-take choices) stated? [Measurability, Spec §SC-001]
- [ ] CHK014 - Is "stores nothing" measurable for every refusal? [Measurability, Spec §SC-003]
- [ ] CHK015 - Is byte identity of the whole-take payload measurable? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are reversed-order pairs, unknown sections and empty labels addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is the agent refusal scenario covered for section choices? [Coverage, Spec §US1 AS5]

## Non-Functional, Privacy and Assumptions

- [ ] CHK018 - Are person-only and local-only (never a role context or provider payload) stated for section choices? [Privacy, Spec §FR-008]
- [ ] CHK019 - Is it stated that takes, versions and music are never changed? [Non-Functional, Spec §FR-009]
- [ ] CHK020 - Are the GUI and command-line surfaces explicitly out of scope with proposed splits? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
