# Review Checklist: A proposal can still be merged after an earlier tempo change (MG-4156)

**Purpose**: Requirements-quality review before implement (tempo rule, tempo clash, metre rule, skipped notice, doors)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the work is done.
`/speckit-implement` reads these markers and never changes them.

## Tempo rule

- [ ] CHK001 Is it stated for every position of a tempo change (first bar, inside the proposal's bars, after them) whether it may refuse a proposal? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK002 Is "tempo change" defined precisely enough to tell it from a metre change (tempo list and declared flag versus time signature)? [Clarity, Spec §Assumptions]
- [ ] CHK003 Is the tempo the merged song keeps stated for each case (only the song changed it, only the proposal, both)? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK004 Is the change to the passed MG-2169 behaviour (tempo inside the bars) named explicitly rather than left implicit? [Consistency, Spec §Clarifications]

## Tempo clash

- [ ] CHK005 Is "asks which one counts" turned into an observable outcome on the command line (code, exit, message, what is stored)? [Measurability, Spec §FR-003]
- [ ] CHK006 Is the wording of both tempos in the message specified (unit, rounding, several tempo changes)? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is the same-value case (both changed the tempo to the same value) defined? [Edge Case, Spec §US2 scenario 2]

## Metre rule

- [ ] CHK008 Is it required that a metre change still refuses and that the message names the metre, not the tempo, when both changed? [Completeness, Spec §FR-004]

## Skipped notice

- [ ] CHK009 Are the exact conditions for `skipped` given, and is the case without a moved head kept as today? [Clarity, Spec §FR-006, §US4]
- [ ] CHK010 Is the choice "say" over "check" for AC-4 recorded with its reason? [Assumption, Spec §Assumptions]

## Doors and scope

- [ ] CHK011 Are all ways to reach the rule named (accept with the option, the proposals check, accept with the head id), and is it stated which ways are out of scope (MCP promote, studio window, MG-1238 scoped proposals)? [Coverage, Spec §FR-005, §Assumptions, Plan §Doors]
- [ ] CHK012 Do the success criteria name a planted fault that today's rule would fail? [Measurability, Spec §SC-001]
- [ ] CHK013 Is the dry run's behaviour for every new outcome stated? [Edge Case, Spec §Edge Cases]

## Notes

- Items are judged one by one below after generation.
