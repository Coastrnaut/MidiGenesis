# Report Lines Requirements Checklist: MG-4163

**Purpose**: Check the four report-line requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer who did not write the spec found the item met; it does not mean work is done. Left open for that reviewer.

## Clarity

- [ ] CHK001 - Is the scope of the overlap memory (which channels, which tracks) stated? [Clarity, Spec §FR-001, Edge Cases]
- [ ] CHK002 - Is the ring-out tolerance a stated length, not "natural"? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK003 - Is it stated which note form.extra_bars names when several ring past the end? [Clarity, Spec §FR-003]
- [ ] CHK004 - Is it stated which tracks the overlap warning names when more than two tracks hold the key? [Clarity, Spec §FR-001, Clarifications]

## Completeness

- [ ] CHK005 - Is the severity of each new line stated (warning or note) and its effect on pass or fail? [Completeness, Spec §FR-002, FR-005]
- [ ] CHK006 - Is it stated that no song, note, tempo or metric changes? [Completeness, Spec §FR-006]
- [ ] CHK007 - Is the CHART input claim backed by a named source? [Assumption, Spec §Assumptions]
- [ ] CHK008 - Is the before-and-after list of committed-plan warnings defined (which plans, which command, where kept)? [Completeness, Spec §SC-004]

## Coverage

- [ ] CHK009 - Are clean twins required for each planted case? [Coverage, Spec §SC-001]
- [ ] CHK010 - Are format 0 files, tick-0 tempos and tempos on a bar line covered? [Edge Case, Spec §US3, Edge Cases]
- [ ] CHK011 - Are muted tracks and overlaps inside one track covered? [Edge Case, Spec §Edge Cases]

## Consistency

- [ ] CHK012 - Does the split line's scope (format 1 and 2) agree between FR-004, US3 and Clarifications? [Consistency]
- [ ] CHK013 - Do the planted checks of FR-007 match the planted faults named in AC-1 and AC-2? [Consistency, Spec §FR-007]

## Measurability

- [ ] CHK014 - Can SC-001 be counted per case ("exactly one line")? [Measurability, Spec §SC-001]
