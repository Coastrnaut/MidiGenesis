# Review Checklist: Accepting or merging keeps the title (MG-4120)

**Purpose**: Requirements-quality review before implement (title rule, metre of an empty song, doors, export)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the work is done.
`/speckit-implement` reads these markers and never changes them.

## Title rule

- [ ] CHK001 Is the outcome defined for each title case: only the other version changed it, both changed it, neither, part-merge? [Completeness, Spec §FR-001..003, §US1 scenario 3]
- [ ] CHK002 Is "changed" defined against one reference version, consistently with tempo and key? [Clarity, Spec §Assumptions]
- [ ] CHK003 Is the default title ("Untitled") case decided without a hidden special rule? [Edge Case, Spec §Clarifications, §Edge Cases]
- [ ] CHK004 Is it stated whether a lock can stop the title from being taken? [Edge Case, Spec §Edge Cases]

## Metre of an empty song

- [ ] CHK005 Is "a song without notes" defined precisely, including when it is judged (before the merge)? [Clarity, Spec §Assumptions, §Clarifications]
- [ ] CHK006 Are all metre outcomes defined (empty whole-song, empty part-merge, with notes, both changed) with their reasons? [Completeness, Spec §FR-006, §US5]
- [ ] CHK007 Is it clear that the MG-3563 metre rule for songs with notes is unchanged? [Consistency, Spec §FR-006, §Assumptions]

## Doors and export

- [ ] CHK008 Are all ways of accepting a version named that must follow the rule? [Coverage, Spec §FR-004, Plan §Doors]
- [ ] CHK009 Is the exported MIDI title named as the place the person sees the result, for both the main song and the draft? [Completeness, Spec §FR-005, §US4]
- [ ] CHK010 Does a success criterion name a planted fault that today's merge would fail? [Measurability, Spec §SC-001]
- [ ] CHK011 Is the preview-only case (no apply) covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Is the shared-file dependency on the other agent's merge change recorded? [Dependency, Spec §Assumptions, Plan §Summary]

## Notes

- Items are judged one by one below after generation.
