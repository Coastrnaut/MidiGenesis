# Drums and Parts Checklist: MG-2073

**Purpose**: review the wording of the requirements for kicks, chords, fills and stored songs
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the requirement text is good enough, not that the code is done. Reviewed by the feature agent (autonomous run).

- [x] CHK001 Is the sync check named, with the parts it reads and its limit? [Measurability, Spec US1.4]
- [x] CHK002 Is it defined what the drums take from the chords and when the bass decides? [Clarity, FR-006, Clarifications]
- [x] CHK003 Is "fit" of a fill defined so that it can be counted? [Clarity, FR-007, US2.2]
- [x] CHK004 Is the placement of fills defined for the last section and for sections without drums? [Edge Case, US2.1, Edge Cases]
- [x] CHK005 Are locked notes, off-grid onsets and silent parts covered? [Coverage, Edge Cases]
- [x] CHK006 Is it required that stored songs keep their notes? [Compatibility, FR-008, SC-002]
- [x] CHK007 Is the conflict with `--kick-bass` defined with its refusal? [Exception Flow, FR-006]
- [x] CHK008 Does each of the two acceptance texts have a case that must fail? [Acceptance Criteria, US1.4, US2.1]
- [x] CHK009 Is the scope (generate and stored requests) stated, with the later step? [Scope, Assumptions]
