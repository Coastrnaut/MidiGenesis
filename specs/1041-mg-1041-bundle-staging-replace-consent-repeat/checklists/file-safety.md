# File Safety and Reproducibility Requirements Checklist (MG-1041)

**Purpose**: Unit tests for the requirements text of MG-1041
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all error codes (exists, unsafe name, no parent, io, swap) and when each applies specified? [Completeness, Spec §FR-002..FR-005]
- [x] CHK002 Is the order of replace steps (stage, complete, move old aside, move new in, remove old) specified? [Completeness, Spec §FR-003]
- [x] CHK003 Is the restore behavior on a failed swap specified, including the message? [Completeness, Spec §US1-4, §FR-003]
- [x] CHK004 Are the consent mechanisms for every product caller named (CLI flag, Studio prompt, others)? [Completeness, Spec §FR-004, §Clarifications]
- [x] CHK005 Are the identity contract's file lists and build-dependent fields enumerated? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK006 Is "traversal" defined precisely enough to tell refused names from rewritten names? [Clarity, Spec §FR-005, §Clarifications]
- [x] CHK007 Is the helper folder naming rule (unique token) and who may remove them stated? [Clarity, Spec §FR-001, §Edge Cases]
- [x] CHK008 Is the Studio prompt text and default button specified? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 Is the behavior change for silent replacement consistent with the Assumptions note and the planning note? [Consistency, Spec §Assumptions]
- [x] CHK010 Are the safe-name examples consistent with the stated rule (CON, aux.txt, a:b*c?, AC/DC)? [Consistency, Spec §US2]
- [x] CHK011 Is the audio exclusion consistent between FR-006, US3 and the identity block? [Consistency, Spec §FR-006, §US3]

## Acceptance Criteria Quality

- [x] CHK012 Are success criteria stated as exact counts (0 folders changed, 100% identical)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK013 Does every fault case have a hand-typed expected outcome requirement? [Measurability, Spec §FR-007]
- [x] CHK014 Is a planted identity break (one changed MIDI byte) required to fail? [Measurability, Spec §US3-3]

## Scenario and Edge Case Coverage

- [x] CHK015 Are user folders named like helper folders protected? [Edge Case, Spec §US1-3]
- [x] CHK016 Are a target that is a file, a locked target and a read-only parent covered? [Edge Case, Spec §Edge Cases, §US2-5]
- [x] CHK017 Is Unicode name handling covered? [Coverage, Spec §US2-2]

## Dependencies and Assumptions

- [x] CHK018 Are MG-1025 and MG-1040 predecessors and the S17 order stated? [Dependency, Spec §Input]
- [x] CHK019 Is the production MIDI folder declared out of scope with the reason? [Assumption, Spec §Assumptions]
- [x] CHK020 Is the split with MG-1077 (recovery wording) stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
- Review 2026-12-09: 20/20 met after one fix: CHK001 (FR-008 lists every error code and when it applies).
