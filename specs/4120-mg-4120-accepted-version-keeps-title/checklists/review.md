# Review Checklist: Accepting or merging keeps the title (MG-4120)

**Purpose**: Requirements-quality review before implement (title rule, metre of an empty song, doors, export)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the work is done.
`/speckit-implement` reads these markers and never changes them.

## Title rule

- [x] CHK001 Is the outcome defined for each title case: only the other version changed it, both changed it, neither, part-merge? [Completeness, Spec §FR-001..003, §US1 scenario 3]
  - met: FR-001 (only the other: taken), FR-002 (both: both_changed), FR-003 (part: outside_scope), US1 scenario 3 (same: nothing).
- [x] CHK002 Is "changed" defined against one reference version, consistently with tempo and key? [Clarity, Spec §Assumptions]
  - met: Assumptions first bullet (against the common version, as tempo and key).
- [x] CHK003 Is the default title ("Untitled") case decided without a hidden special rule? [Edge Case, Spec §Clarifications, §Edge Cases]
  - met: Clarifications Q1 (plain rule, no default special case) and the reworded Edge Cases line.
- [x] CHK004 Is it stated whether a lock can stop the title from being taken? [Edge Case, Spec §Edge Cases]
  - met: Edge Cases (taking the title changes no note, so a lock never stops it).

## Metre of an empty song

- [x] CHK005 Is "a song without notes" defined precisely, including when it is judged (before the merge)? [Clarity, Spec §Assumptions, §Clarifications]
  - met: Assumptions (the current song before the merge, tracks with no note; chords, sections, empty tracks do not count) and Clarifications Q2.
- [x] CHK006 Are all metre outcomes defined (empty whole-song, empty part-merge, with notes, both changed) with their reasons? [Completeness, Spec §FR-006, §US5]
  - met: FR-006 and US5 scenarios 1-3 (taken; metre_not_merged; both_changed; outside_scope).
- [x] CHK007 Is it clear that the MG-3563 metre rule for songs with notes is unchanged? [Consistency, Spec §FR-006, §Assumptions]
  - met: FR-006 "otherwise the metre rule of MG-3563 holds unchanged" and the Assumptions bullet.

## Doors and export

- [x] CHK008 Are all ways of accepting a version named that must follow the rule? [Coverage, Spec §FR-004, Plan §Doors]
  - met: FR-004 names promote, merge, the studio merge and approval, MCP song.merge/song.promote; plan Doors table.
- [x] CHK009 Is the exported MIDI title named as the place the person sees the result, for both the main song and the draft? [Completeness, Spec §FR-005, §US4]
  - met: FR-005 (main song export) and US4 (draft branch export).
- [x] CHK010 Does a success criterion name a planted fault that today's merge would fail? [Measurability, Spec §SC-001]
  - met: SC-001 (today's merge planted back leaves "Untitled").
- [x] CHK011 Is the preview-only case (no apply) covered? [Edge Case, Spec §Edge Cases]
  - met: Edge Cases last bullet (preview names the same parts, stores nothing).
- [x] CHK012 Is the shared-file dependency on the other agent's merge change recorded? [Dependency, Spec §Assumptions, Plan §Summary]
  - met: Assumptions last bullet and plan Summary (MG-4159 edits the same block).

## Notes

- Items are judged one by one below after generation.
