# Build Requirements Quality Checklist: Studio theory CLI (MG-757)

**Purpose**: Unit tests for the requirements of MG-757 (domain set: build), before /speckit-tasks
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation
is done. Audience: the feature agent and the lead at merge; depth: merge gate.

## Requirement Completeness

- [ ] CHK001 - Does each user story have Given/When/Then scenarios, including the refusal cases (unknown rule, `as` profile, bad bass weight)? [Completeness, Spec §User Scenarios]
- [ ] CHK002 - Is the accepted rule-id set enumerated for `--rules` (all three families and the default)? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are the result schemas named for all three commands, with their top-level fields? [Completeness, Spec §Key Entities]
- [ ] CHK004 - Are the catalog, command-catalog and audit coverage-map obligations stated for the new commands? [Completeness, Spec §FR-001]
- [ ] CHK005 - Is every field of the exported note list derived by a stated rule (voices, ranks, ppq, meter, bars, chords, key, phrase ends)? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK006 - Is "equal to the product result" defined precisely (canonical JSON, byte for byte, after rule filtering)? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is the `outcome` verdict defined for both commands without overloading exit codes? [Clarity, Spec §FR-004, §Terms]
- [ ] CHK008 - Is "the R6-004 songs" pinned to a concrete fixture set? [Clarity, Spec §Assumptions]
- [ ] CHK009 - Are the fields an SMF cannot carry named, with what the export writes for each? [Clarity, Spec §US3, §Assumptions L1]

## Requirement Consistency

- [ ] CHK010 - Do the Key Entities fields of the note list agree with FR-006 and the plan (no field promised in one and dropped in the other)? [Consistency, Spec §Key Entities, Plan §Design]
- [ ] CHK011 - Do the exit codes in the error scenarios agree with the R6-061 table in Terms and FR-007? [Consistency, Spec §FR-005, §FR-007]
- [ ] CHK012 - Is the `as` refusal consistent with MG-876's blocked state (no value promised)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK013 - Is each success criterion measurable (percent equal, field-by-field equality, named tests)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK014 - Are the evidence logs of the named tests named (location and content)? [Measurability, Plan §Evidence]

## Edge Case and Non-Functional Coverage

- [ ] CHK015 - Are drum tracks, empty songs, `--out` refusals and batch mode addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK016 - Are offline, read-only, deterministic and no-credential/no-home-path output rules stated? [Non-Functional, Spec §FR-008, §FR-010]
- [ ] CHK017 - Is the independence rule stated (product code and tests never read the Python reference; the legacy program gains nothing)? [Dependency, Spec §FR-009, Gap]
- [ ] CHK018 - Is the checker refusal behaviour (a family that does not apply) specified, including for polyphonic pop songs? [Edge Case, Spec §US1-4, Plan §Known issues]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
