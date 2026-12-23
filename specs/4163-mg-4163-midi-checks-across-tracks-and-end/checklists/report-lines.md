# Report Lines Requirements Checklist: MG-4163

**Purpose**: Check the four report-line requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer who did not write the spec found the item met; it does not mean work is done. Left open for that reviewer.

## Clarity

- [x] CHK001 - Is the scope of the overlap memory (which channels, which tracks) stated? [Clarity, Spec §FR-001, Edge Cases] (right, rechecks/round3-boxes-m.md: FR-001 per channel of one port, not channel 10, sounding tracks; Edge Cases)
- [x] CHK002 - Is the ring-out tolerance a stated length, not "natural"? [Clarity, Spec §FR-003, Clarifications] (right, rechecks/round3-boxes-m.md: FR-003 and Clarifications, one bar, the length of the bar after the requested end)
- [x] CHK003 - Is it stated which note form.extra_bars names when several ring past the end? [Clarity, Spec §FR-003] (right, rechecks/round3-boxes-m.md: FR-003 the note that ends last; tie: lower track, then lower note id)
- [x] CHK004 - Is it stated which tracks the overlap warning names when more than two tracks hold the key? [Clarity, Spec §FR-001, Clarifications] (right, rechecks/round3-boxes-m.md: FR-001 and Clarifications, the note's own track and the first other track in song order that still sounds)

## Completeness

- [x] CHK005 - Is the severity of each new line stated (warning or note) and its effect on pass or fail? [Completeness, Spec §FR-002, FR-005] (right, rechecks/round3-boxes-m.md: FR-002 warning whatever the policy, FR-003 hard with the exit code unchanged, FR-004/005 note lines)
- [x] CHK006 - Is it stated that no song, note, tempo or metric changes? [Completeness, Spec §FR-006] (right, rechecks/round3-boxes-m.md: FR-006)
- [x] CHK007 - Is the CHART input claim backed by a named source? [Assumption, Spec §Assumptions] (right, rechecks/round3-boxes-m.md: Assumptions, chart_analysis.cpp reads the song's metrics, not these checks)
- [x] CHK008 - Is the before-and-after list of committed-plan warnings defined (which plans, which command, where kept)? [Completeness, Spec §SC-004] (right, rechecks/round3-boxes-m.md: SC-004 defines all three; the second half is not done, T014)

## Coverage

- [x] CHK009 - Are clean twins required for each planted case? [Coverage, Spec §SC-001] (right, rechecks/round3-boxes-m.md: SC-001 "each of their clean twins gives none")
- [x] CHK010 - Are format 0 files, tick-0 tempos and tempos on a bar line covered? [Edge Case, Spec §US3, Edge Cases] (right, rechecks/round3-boxes-m.md: US3 AC3 format 0; Edge Cases and FR-005 tick 0 and bar line)
- [x] CHK011 - Are muted tracks and overlaps inside one track covered? [Edge Case, Spec §Edge Cases] (right, rechecks/round3-boxes-m.md: Edge Cases, muted left out; inside one track today's check, not twice)

## Consistency

- [x] CHK012 - Does the split line's scope (format 1 and 2) agree between FR-004, US3 and Clarifications? [Consistency] (right, rechecks/round3-boxes-m.md: FR-004 "format 1 or 2", Clarifications the same, US3 AC1 format 1 and AC3 format 0)
- [x] CHK013 - Do the planted checks of FR-007 match the planted faults named in AC-1 and AC-2? [Consistency, Spec §FR-007] (right, rechecks/round3-boxes-m.md: per-track memory is AC-1's, start-only is AC-2's planted fault)

## Measurability

- [x] CHK014 - Can SC-001 be counted per case ("exactly one line")? [Measurability, Spec §SC-001] (right, rechecks/round3-boxes-m.md: SC-001)
