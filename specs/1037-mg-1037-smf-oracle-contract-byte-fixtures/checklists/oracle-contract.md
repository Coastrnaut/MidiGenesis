# Oracle Contract Requirements Checklist: SMF oracle contract byte fixtures, error offsets and note tuples

**Purpose**: Unit tests for the requirements of MG-1037 (independence, fixture provenance, offsets, tuple rules,
parity preservation)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.
Depth: standard. Audience: PR reviewer and independent QA.

## Requirement Completeness

- [x] CHK001 Are all three plan acceptance ids (R8F11-AC01, AC02, AC05) mapped to named scenarios and tests? [Traceability, Spec §User Stories 1-2, §SC-001..002]
- [x] CHK002 Are the S-1 fold items (tuple, scaling, unclosed note, maps apart, region rule, no channel, `--tuples`) each covered by a requirement? [Completeness, Spec §FR-009..FR-014]
- [x] CHK003 Are the S-6 cases G09, G10a, G10b, G10c, G14 (both encodings) and G17 each named with their expected result? [Completeness, Spec §US3]
- [x] CHK004 Is the track-identity ruling (name key, index recorded, ambiguity flag, tie by index) fully stated? [Completeness, Spec §FR-012]
- [x] CHK005 Is the fixture provenance requirement (hand-typed, never product-written, pinned digest) stated with how it is checked? [Completeness, Spec §FR-001..FR-002]
- [x] CHK006 Are the refusal fields (reason, offset, track, status) and their meaning for header faults defined? [Completeness, Spec §FR-004, §FR-018]

## Requirement Clarity

- [x] CHK007 Is "byte offset" defined precisely enough (0-based, which byte for each fault class) to be counted by hand? [Clarity, Spec §Clarifications, §FR-018]
- [x] CHK008 Is "before allocation" for oversize chunks stated as a checkable rule rather than an internal detail? [Clarity, Spec §FR-007]
- [x] CHK009 Is the canonical JSON ordering (keys, tuples, flags) specified exactly? [Clarity, Spec §FR-014, contracts/oracle-smf-cli.md]
- [x] CHK010 Is "program" defined for tracks with none and with several program changes? [Clarity, Spec §FR-011]
- [x] CHK011 Is the mutation run bounded by a stated seed, count and pass rule? [Clarity, Spec §FR-015]

## Requirement Consistency

- [x] CHK012 Is the per-note `ppq_not_integral` rule consistent with S6 G10b ("no rounded tuple") and with MG-1102 owning file-level scoring? [Consistency, Spec §Clarifications, §Assumptions]
- [x] CHK013 Is the strict pairing mode kept unchanged while the reporting mode is added, without conflicting statements? [Consistency, Spec §FR-008, §US1 scenario 3]
- [x] CHK014 Do the parity-preservation requirement and the new offset output avoid touching any pinned text? [Consistency, Spec §FR-005..FR-006]
- [x] CHK015 Is T2's byte identity with T1 consistent with the output layout (no division in the body)? [Consistency, Spec §US3 T2, contracts]

## Acceptance Criteria Quality

- [x] CHK016 Are success criteria stated as counts or exact matches (100%, N/N, 0 crashes)? [Measurability, Spec §SC-001..SC-006]
- [x] CHK017 Does each planted wrong expectation have a stated rejection rule that names the field? [Measurability, Spec §FR-016, §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK018 Are negative cases defined for each malformed class in AC05 (long VLQ, VLQ past chunk, running status after meta, high-bit data byte)? [Coverage, Spec §US2]
- [x] CHK019 Are empty-track, unmatched-off, duplicate same-onset notes and SMPTE division edge cases addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK020 Is a missing note-off covered in both strict and reporting modes? [Coverage, Spec §US1 scenario 3]

## Non-Functional, Dependencies and Assumptions

- [x] CHK021 Is the independence constraint (standard library only, no product include or link, author did not read product SMF code) stated? [Constraint, Spec §Scope boundary, research R7]
- [x] CHK022 Are the plan predecessors MG-1018/MG-1023 addressed with a stated reason this feature needs none of their code? [Dependency, Spec §Assumptions]
- [x] CHK023 Are the consumers (MG-1038, MG-1102, MG-1045) and the fixture location they read named? [Dependency, Spec §Input, §Assumptions]
- [x] CHK024 Is the rule for corrections to the pinned S6/H10 sources stated (never edited, amendment note)? [Assumption, Spec §Assumptions]
- [x] CHK025 Is the platform portability of the test driver (no shell, no Python) stated? [Non-Functional, plan §Technical Context]

## Notes

- `/speckit-implement` reads checklist state; markers are set by the reviewer evaluation step.
