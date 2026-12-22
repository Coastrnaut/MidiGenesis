# Import Warnings Requirements Quality Checklist: MG-2742

**Purpose**: Unit tests for the requirements of the three import warnings (completeness, clarity, consistency, unchanged outputs, traceability)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the set of legacy commands that print the warnings defined, including which inputs are covered? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is the exact line form specified for plausibility codes, other codes and open notes on the legacy commands? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is the condition for tolerating a missing End Of Track defined precisely enough to exclude truncated chunks? [Completeness, Spec §FR-003, US2 scenario 3]
- [ ] CHK004 - Are the three assumed defaults and the value assumed for each named? [Completeness, Spec §FR-005]
- [ ] CHK005 - Is the place where the new codes are documented for users stated? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 - Is "at tick 0" the stated test for "absent", and is a later first tempo addressed? [Clarity, Spec §FR-005, Edge Cases]
- [ ] CHK007 - Are the track and tick reported for `import.missing_eot` defined (numbering base, which tick)? [Clarity, Clarifications]
- [ ] CHK008 - Is the exact message text of `import.defaults_assumed`, including the joining of one, two or three names, fixed? [Clarity, Clarifications, contracts/import-warnings.md]

## Requirement Consistency

- [ ] CHK009 - Do the legacy-command line forms match the ones `midigenesis validate` already prints (MG-879)? [Consistency, Spec §FR-001]
- [ ] CHK010 - Is the workspace output of `import.missing_eot` consistent with the aggregated `xN` rule MG-879 kept for non-plausibility codes? [Consistency, Spec §US2, contracts]
- [ ] CHK011 - Is the restriction of the tolerance to the workspace import consistent between FR-003, FR-004 and the Assumptions? [Consistency]

## Unchanged-Output Guarantees

- [ ] CHK012 - Is it required that standard output and written files of the legacy commands stay byte-identical? [Completeness, Spec §FR-002]
- [ ] CHK013 - Is it required that the imported song (notes, tempo map, meters, key) is the same with or without the warnings? [Completeness, Spec §FR-006]
- [ ] CHK014 - Is the unchanged export.smf_contract refusal list stated as a requirement, not only a hope? [Measurability, Spec §FR-004, SC-002]
- [ ] CHK015 - Is the behaviour of `--lenient` imports stated as unchanged? [Coverage, Edge Cases]

## Acceptance Criteria and Traceability

- [ ] CHK016 - Does each acceptance ask (AC-1..AC-3) map to one named test (`backlog.r8_469.ac01..ac03`)? [Traceability, Spec §US1-US3]
- [ ] CHK017 - Is the planted fault for each test (warning removed, MG-879 behaviour restored) stated? [Measurability, Spec §SC-004]
- [ ] CHK018 - Are the counts in the success criteria (files, warnings, defaults named) exact numbers? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK019 - Are combined cases (missing End Of Track plus implausible values; several tracks without End Of Track) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 - Is the dangling-note handling of a track without End Of Track defined? [Edge Case, Clarifications]
- [ ] CHK021 - Is the clean-file case (no warning at all) defined for each surface? [Coverage, Spec §US1 scenario 3, US3 scenario 3]

## Dependencies and Assumptions

- [ ] CHK022 - Are the excluded asks (preset-looking values, the studio window import) stated with reasons? [Assumption, Spec §Assumptions]
- [ ] CHK023 - Are the offline, no-provider and Qt-free constraints stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
