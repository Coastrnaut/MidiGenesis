# Build Requirements Quality Checklist: Studio theory CLI (MG-757)

**Purpose**: Unit tests for the requirements of MG-757 (domain set: build), before /speckit-tasks
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation
is done. Audience: the feature agent and the lead at merge; depth: merge gate.

## Requirement Completeness

- [x] CHK001 - Does each user story have Given/When/Then scenarios, including the refusal cases (unknown rule, `as` profile, bad bass weight)? [Completeness, Spec §User Scenarios]
- [x] CHK002 - Is the accepted rule-id set enumerated for `--rules` (all three families and the default)? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the result schemas named for all three commands, with their top-level fields? [Completeness, Spec §Key Entities]
- [x] CHK004 - Are the catalog, command-catalog and audit coverage-map obligations stated for the new commands? [Completeness, Spec §FR-001]
- [x] CHK005 - Is every field of the exported note list derived by a stated rule (voices, ranks, ppq, meter, bars, chords, key, phrase ends)? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is "equal to the product result" defined precisely (canonical JSON, byte for byte, after rule filtering)? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the `outcome` verdict defined for both commands without overloading exit codes? [Clarity, Spec §FR-004, §Terms]
- [x] CHK008 - Is "the R6-004 songs" pinned to a concrete fixture set? [Clarity, Spec §Assumptions]
- [x] CHK009 - Are the fields an SMF cannot carry named, with what the export writes for each? [Clarity, Spec §US3, §Assumptions L1]

## Requirement Consistency

- [x] CHK010 - Do the Key Entities fields of the note list agree with FR-006 and the plan (no field promised in one and dropped in the other)? [Consistency, Spec §Key Entities, Plan §Design]
- [x] CHK011 - Do the exit codes in the error scenarios agree with the R6-061 table in Terms and FR-007? [Consistency, Spec §FR-005, §FR-007]
- [x] CHK012 - Is the `as` refusal consistent with MG-876's blocked state (no value promised)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK013 - Is each success criterion measurable (percent equal, field-by-field equality, named tests)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 - Are the evidence logs of the named tests named (location and content)? [Measurability, Plan §Evidence]

## Edge Case and Non-Functional Coverage

- [x] CHK015 - Are drum tracks, empty songs, `--out` refusals and batch mode addressed? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Are offline, read-only, deterministic and no-credential/no-home-path output rules stated? [Non-Functional, Spec §FR-008, §FR-010]
- [x] CHK017 - Is the independence rule stated (product code and tests never read the Python reference; the legacy program gains nothing)? [Dependency, Spec §FR-009, Gap]
- [x] CHK018 - Is the checker refusal behaviour (a family that does not apply) specified, including for polyphonic pop songs? [Edge Case, Spec §US1-4, Plan §Known issues]

## Notes

- Review 2026-12-06: CHK005 fixed (bar-count rule added to FR-006); CHK010 fixed (Key Entities dropped
  `derived_from`, which the plan cannot fill; `not_carried` kept); CHK017 fixed (independence rule B5 added to FR-009).
  All other items met as written. 18/18.

- `/speckit-implement` reads checklist state but does not change markers.
