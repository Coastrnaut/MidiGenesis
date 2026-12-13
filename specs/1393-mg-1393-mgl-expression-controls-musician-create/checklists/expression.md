# Expression Requirements Checklist: Pressure and MPE in an MGL plan

**Purpose**: Check the requirements, not the code
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean the work is done.

- [x] CHK001 - Are both kinds of pressure specified with value range and place in the text and the JSON form? [Completeness, Spec §FR-001]
- [x] CHK002 - Is "never as a controller" stated so that it can be counted? [Measurability, Spec §FR-002, §SC-001]
- [x] CHK003 - Is it defined how an MPE zone is announced and which channels its voices use? [Clarity, Spec §FR-004, contract]
- [x] CHK004 - Is the behavior of two events at the same place defined? [Edge Case, Spec §Edge Cases]
- [x] CHK005 - Are old plans that use PRESSURE as a name covered? [Coverage, Spec §FR-006]
- [x] CHK006 - Is the report for a song without these events defined? [Coverage, Spec §FR-005]
- [x] CHK007 - Is the way back from MIDI to a plan stated as in or out of scope? [Scope, Spec §Assumptions]


## Review

2026-12-12: 7 of 7 met.
