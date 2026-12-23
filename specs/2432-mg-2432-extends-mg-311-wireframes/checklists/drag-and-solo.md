# Drag and Solo checklist: MG-2432 Extends MG-311 Wireframes

**Purpose**: Requirements quality of AC-1 (Solo at the compact size) and AC-2 (a held drag through an unrelated change), and of their tests on the user's way (reviewer-owned; `[x]` means the reviewer judged the item met)
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## AC-1: Solo control

- [ ] CHK001 - Are both window sizes stated in pixels, with the layout they apply to? [Clarity, Spec §Clarifications, §FR-001]
- [ ] CHK002 - Is "shown" defined measurably (wholly inside the visible area, scroll at the start, enabled)? [Measurability, Spec §FR-001]
- [ ] CHK003 - Are both the pointer and the keyboard path to the Solo control specified, with the expected song change? [Coverage, Spec §US1-2]
- [ ] CHK004 - Is the song size of the test (13 tracks) stated and tied to a success criterion? [Measurability, Spec §SC-001]
- [ ] CHK005 - Is it stated what may shorten at the compact size and what never may? [Edge Case, Spec §Edge Cases]
- [ ] CHK006 - Is the planted copy described concretely enough that it fails only because Solo is out of view? [Clarity, Spec §US1-4, plan §Design 3]
- [ ] CHK007 - Is the "test only unless it fails" rule stated, with where its result is recorded? [Assumption, Spec §Assumptions]

## AC-2: held drag

- [ ] CHK008 - Is the keep rule stated as a closed list of things that must be unchanged (scope identity, in-scope notes and locks, time map)? [Completeness, Spec §FR-003]
- [ ] CHK009 - Is the time-map addition marked as a lead default beyond the ruling, with a reason? [Traceability, Spec §Clarifications, research.md R3]
- [ ] CHK010 - Is each ending case listed with what happens (selection restored, nothing applied)? [Coverage, Spec §US2-2, §US2-3, §FR-004]
- [ ] CHK011 - Are settings of an in-scope track that keep the drag (mute, solo, name, program, channel) separated from those that end it (hidden, not editable)? [Clarity, Spec §Clarifications, §Edge Cases]
- [ ] CHK012 - Is the result of releasing a kept drag specified (one edit, one undo step, current song)? [Completeness, Spec §FR-005]
- [ ] CHK013 - Are multi-track drags, undo or redo during a drag, removed or added tracks and an unbuildable scene addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is it stated that MG-2161's refusal of a drag landing on another track is unchanged? [Consistency, plan §Design 6]
- [ ] CHK015 - Is the planted copy for AC-2 tied to the case it must fail? [Traceability, Spec §US2-4, §SC-003]

## User's way and scope

- [ ] CHK016 - Do both ACs name a test that goes through the studio window offscreen, with its CTest name? [Coverage, Spec §FR-002, §FR-006, quickstart.md]
- [ ] CHK017 - Is it stated that the MG-311 drawings and their check do not change? [Scope, Spec §Assumptions]
- [ ] CHK018 - Is the split between AC-1 and AC-2 (disjoint files, separate builds) stated? [Dependency, Spec §Assumptions, plan §Technical Context]

## Notes

- `/speckit-implement` reads these markers and does not change them.
