# Requirements Quality Checklist: MG-3688 genre selection

**Purpose**: Unit tests for the requirements of genre-based profile and keymap selection
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied. Reviewed by the feature agent
under the autonomous run (lead decision).

## Completeness

- [x] CHK001 - Are both consumers (acceptance and factory post) given genre selection requirements? [Spec §FR-002, §FR-006]
- [x] CHK002 - Are the fields of the selection record listed exactly? [Spec §FR-005, contracts/genre-selection.md]
- [x] CHK003 - Is batch acceptance covered? [Spec §FR-002a]
- [x] CHK004 - Is the table's own version named in every record? [Spec §FR-005]

## Clarity

- [x] CHK005 - Is the refusal wording for a genre without a keymap fixed? [Spec §US2, contracts]
- [x] CHK006 - Is it stated which industrial weights version is selected and why? [Spec §Clarifications, Assumptions]
- [x] CHK007 - Is the conflict between genre selection and explicit keymap flags defined? [Spec §FR-004, §FR-006]

## Consistency

- [x] CHK008 - Do the spec and contract agree on error codes and messages (factory.genre_no_keymap, verdict error text)? [contracts/genre-selection.md]
- [x] CHK009 - Is "never another genre's keymap" consistent with the explicit --keymap path staying available? [Spec §FR-003, §FR-008]

## Acceptance criteria

- [x] CHK010 - Is parity measurable (field-by-field equality with one expected file)? [Spec §SC-001, §FR-007]
- [x] CHK011 - Is "existing paths unchanged" measurable by existing tests? [Spec §SC-004]

## Edge cases

- [x] CHK012 - Are an unknown genre, a missing keymap resource and a stale table covered? [Spec §Edge Cases, §US2]
- [x] CHK013 - Is a contract whose weights or dialect differ from the genre covered? [Spec §FR-002, §US1]

## Dependencies

- [x] CHK014 - Are MG-3683 (versions), MG-3685 (keymap) and MG-3678 (factory keymap) named? [Spec §Input]
