# Write-check Requirements Checklist: MG-4113

**Purpose**: Requirements quality of the studio command line's write check (bounded count, what the write uses, whole
history elsewhere, refusal, one rule with MG-4049)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the scope of "the current version" defined, including songs with several branches? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK002 - Is "everything the write uses" enumerated beyond the current versions (an older version, a reused stored object)? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the places that still check the whole history named (opening, health, backup)? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the refusal for a damaged current version specified with its code and what it names? [Completeness, Spec §FR-005, Contract]

## Requirement Clarity

- [x] CHK005 - Is "objects read" defined so that the 1.2 ratio can be counted, not timed? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK006 - Is it stated where the person reads the count without a change to the command's output? [Clarity, Spec Clarifications]
- [x] CHK007 - Is the damaged-page case stated (read by the write versus not read)? [Clarity, Spec Edge Cases]

## Requirement Consistency

- [x] CHK008 - Is the rule for the studio window (MG-4049) and the studio command line stated as one rule without contradiction? [Consistency, Spec §FR-006, Research R5]
- [x] CHK009 - Is the treatment of the other `midigenesis_ws` write commands stated and consistent with the rule? [Consistency, Spec Assumptions]
- [x] CHK010 - Do the contract's outcomes match the user stories (older damage stored, newest damage refused)? [Consistency, Contract, Spec §US2, §US3]

## Acceptance Criteria Quality

- [x] CHK011 - Is the 1 versus 200 versions measure stated with its bound (at most 1.2 times)? [Measurability, Spec §SC-001]
- [x] CHK012 - Is byte identity of a refused write stated as measurable (database bytes before and after)? [Measurability, Spec §SC-003]

## Scenario Coverage

- [x] CHK013 - Are `--dry-run` and read commands stated as unchanged? [Coverage, Spec Edge Cases]
- [x] CHK014 - Is the song that cannot be opened at all covered? [Coverage, Spec Edge Cases]
- [x] CHK015 - Is the error of the check itself (store cannot be read) mapped to an outcome? [Coverage, Data model]

## Dependencies, Assumptions, Verification

- [x] CHK016 - Are MG-4049, MG-564 and MG-335 named as dependencies? [Dependency, Spec Assumptions]
- [x] CHK017 - Is the lead's default (old damage found at the next opening, health or backup) recorded? [Assumption, Spec Assumptions]
- [x] CHK018 - Is the person's-way test named (the `midigenesis_ws studio` and `health` command lines on folders the test makes)? [Traceability, Spec §FR-007, Quickstart]
- [x] CHK019 - Is exactly one planted fault named with the test it must fail? [Traceability, Spec §FR-007, Quickstart]
- [x] CHK020 - Is the Qt-free placement of the check stated? [Constitution II, Plan]
- [x] CHK021 Which public page names this behaviour, and does it change with this feature? (open: added by the record builder, PM rule of 2026-12-23; a reader answers it) -> right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 23 (reader EE at 4af90482cd): docs/cli/README.md:4637-4640, written with this feature

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
