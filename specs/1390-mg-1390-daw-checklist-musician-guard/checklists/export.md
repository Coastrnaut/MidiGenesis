# Export Requirements Checklist: Leave muted tracks out of the exported song file

**Purpose**: Review whether the export requirements are complete, clear and consistent
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature
builder on 2026-12-12 before `/speckit-analyze`, as the repository rule asks.

## Requirement Completeness

- [X] CHK001 Is the content that must be missing from the song file listed (name, notes, controls, articulation keys)? [Completeness, Spec §FR-001]
- [X] CHK002 Is the recorded reason defined for a track that is muted and empty? [Completeness, Spec §Edge Cases]
- [X] CHK003 Is the behaviour defined when no track is left? [Coverage, Spec §FR-005]
- [X] CHK004 Are clips covered as well as stems? [Coverage, Spec §FR-004]

## Requirement Clarity

- [X] CHK005 Is "muted" defined, and is solo excluded? [Clarity, Spec §Assumptions]
- [X] CHK006 Is it clear which number a stem keeps when a track before it is left out? [Clarity, Spec §Edge Cases]
- [X] CHK007 Can a reader of `stems.json` tell where a kept track stands in the song file? [Clarity, Data model]

## Requirement Consistency

- [X] CHK008 Do the rule for unchanged default exports and the rule for the option avoid any conflict? [Consistency, Spec §FR-003, §FR-001]
- [X] CHK009 Is the end time of song and stems stated once and used everywhere? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [X] CHK010 Can every success criterion be measured by reading the exported files? [Measurability, Spec §SC-001..003]
- [X] CHK011 Does the acceptance text of the plan (song file, reason, limitation) map to requirements? [Traceability, Spec §FR-001, §FR-002, §FR-007]

## Notes

- All items were met by the spec as written after `/speckit-clarify`; no spec change was needed.
