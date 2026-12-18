# Export Record Requirements Checklist: MG-3522

**Purpose**: Requirements-quality review of the SoundFont record (privacy, byte guard, determinism, mismatch detection, scope)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it says nothing about implementation.
Reviewed by the slot-2 agent under the lead's standing instruction to review and tick every item before analyze.

## Requirement Completeness

- [x] CHK001 - Are all record fields named, including both licence flags? [Completeness, Spec §FR-003, contracts/soundfont-record.md]
- [x] CHK002 - Are the product paths that write a record listed, and the excluded paths named with a reason? [Completeness, Spec §FR-001, §FR-002, Assumptions]
- [x] CHK003 - Is the source of the licence text defined for every place that builds a SoundFont backend? [Completeness, Spec §FR-008, research R2]
- [x] CHK004 - Are the failure codes of the check and of a failed write defined? [Completeness, Spec §FR-006, Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "unknown licence" defined precisely (empty or only white space)? [Clarity, Spec §FR-004]
- [x] CHK006 - Is "beside a sound file" defined as a concrete file name rule? [Clarity, Spec §FR-001, Assumptions]
- [x] CHK007 - Is "a wrong pair is found" defined by what is compared (hash and size) and what is reported? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 - Do the spec's edge case (64 KiB cut) and the contract's cut rule agree? [Consistency, Spec Edge Cases, contracts]
- [x] CHK009 - Does the "no new CLI verb" clarification agree with FR-006 and the quickstart? [Consistency, Spec Clarifications, §FR-006]

## Privacy and Byte Guard

- [x] CHK010 - Does the spec forbid folder paths, user names, approver names and time stamps in the record? [Privacy, Spec §FR-005]
- [x] CHK011 - Is the renderer name confirmed to hold a file name only, never a folder? [Privacy, Spec Clarifications]
- [x] CHK012 - Is it required that oscillator renders write no record and keep every byte, and that SoundFont sound bytes do not change? [Byte guard, Spec §FR-007, §SC-003, §SC-004]
- [x] CHK013 - Is the blind listening packet explicitly excluded so no listener file names the renderer? [Scope, Spec Edge Cases]

## Determinism and Acceptance Criteria

- [x] CHK014 - Is the record text required to be deterministic (key order, newline, no time stamp)? [Determinism, Spec §FR-003, Clarifications]
- [x] CHK015 - Are SC-001..SC-004 measurable as counts or hash comparisons? [Measurability, Spec §Success Criteria]
- [x] CHK016 - Does each user story have Given/When/Then scenarios? [Coverage, Spec User Stories 1-3]

## Dependencies and Assumptions

- [x] CHK017 - Are the related ids (MG-1247 release statement, MG-2925 preview label, MG-294 approvals) named so scope does not overlap? [Dependency, Spec Input, Assumptions]
- [x] CHK018 - Is the export-assistant exclusion recorded as a reversible decision with its reason? [Assumption, Spec Assumptions, research R1]

## Notes

- Fix made during review: FR-003 now names the licence-cut flag that the edge case and contract use (CHK001, CHK008).
