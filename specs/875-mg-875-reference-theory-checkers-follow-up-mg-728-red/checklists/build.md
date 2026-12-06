# Build Requirements Quality Checklist: Reference theory checkers follow-up (MG-875)

**Purpose**: Unit tests for the requirements of reference version 2, the independence scan, dev scoring and the
frozen set (domain: build).
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met, not that the work is done.

## Requirement Completeness

- [x] CHK001 - Is the default definitions version, and why it is the default, stated? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK002 - Is every version 2 change (C1-C13) mapped to "implemented", "already holds" or "labels only"? [Completeness, Spec §FR-004]
- [x] CHK003 - Are the new result fields of version 2 named with their presence rules? [Completeness, Spec §FR-003, data-model.md]
- [x] CHK004 - Are the protocol contents of the version 2 entry (versions, change log, reading decisions, dev counts, opened files) listed? [Completeness, Spec §FR-009]
- [x] CHK005 - Is the handling of MG-728 dispositions rows deferred to MG-875 specified, including the case of none? [Completeness, Spec §FR-010]
- [x] CHK006 - Is the regeneration procedure of the Frozen hashes block stated with its source command? [Completeness, Spec §FR-011]
- [x] CHK007 - Are evidence logs (command, exit code, sha256, revision) named with their location? [Gap, plan.md]

## Requirement Clarity

- [x] CHK008 - Is "escaping the reference folder" defined precisely enough to decide each path (segment `..` after the prefix)? [Clarity, Spec §FR-001]
- [x] CHK009 - Is "the note sounding at tc - 1" combined with V8 item 2 resolved into one unambiguous selection of n? [Clarity, Spec §RD-V2-1]
- [x] CHK010 - Is "non-chord tone" defined, including unknown spans? [Clarity, Spec §RD-V2-4]
- [x] CHK011 - Is crossing persistence defined with its start, end and threshold? [Clarity, Spec §RD-V2-5]
- [x] CHK012 - Is a "pop passage" and the sep/1 line naming and track index defined? [Clarity, Spec §RD-V2-6]
- [x] CHK013 - Is when pre/1 applies, and what "reported as diagnostic" means, defined? [Clarity, Spec §RD-V2-7]
- [x] CHK014 - Is "byte-identical version 1 output" defined with its comparison set? [Clarity, Spec §FR-002, SC-003]

## Requirement Consistency

- [x] CHK015 - Do the fixture-note requirements (FR-007) agree with the Clarifications answer and US3? [Consistency]
- [x] CHK016 - Do the dev scoring rules of the v2 contract agree with definitions v2 V2 and "Labels of new passages"? [Consistency, contracts/reference-cli-v2.md]
- [x] CHK017 - Are the version 1 selftest cases that version 2 reverses kept under version 1 consistently in FR-008 and Clarifications? [Consistency]
- [x] CHK018 - Is the `--performed` with version 1 behaviour (usage error) stated the same in contract and spec? [Consistency, Gap]

## Acceptance Criteria Quality

- [x] CHK019 - Are SC-001..SC-006 measurable with counts (158, 415, 1 of 1)? [Measurability, Spec §SC]
- [x] CHK020 - Does every user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §User Scenarios]

## Scenario and Edge Case Coverage

- [x] CHK021 - Is the label-versus-text conflict path (exception flow) specified with its record? [Coverage, Spec §FR-006]
- [x] CHK022 - Are rests at tc - 1, rests inside runs and overlapping notes addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK023 - Is the `as` profile under version 2 addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Independence

- [x] CHK024 - Is the B5 independence rule stated with the exact paths not to open? [Security/Independence, Spec §FR-012]
- [x] CHK025 - Are offline, no-spend and no-user-path rules stated? [Privacy, Spec §FR-013]
- [x] CHK026 - Is the runtime bound of each mode stated against the CTest timeout? [Non-Functional, plan.md]
- [x] CHK027 - Are the dependencies (MG-874 merged, MG-876 owns `as`, MG-742 oracle caller) documented? [Dependency, Spec §Assumptions]
- [x] CHK028 - Is "no new Python file, standard library only, python -I" stated? [Constraint, Spec §FR-012]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
