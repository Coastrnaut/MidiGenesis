# Guards Requirements Quality Checklist: Song workspace guards, part 2 (MG-2182)

**Purpose**: Unit tests for the requirements of the four guards (confirmation scope, timing lock, merge recheck, screen
objectives) before tasks and implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.
Defaults (no interaction): depth standard, audience reviewer, focus on the four guards plus the cross-cutting rules.

## Requirement Completeness

- [x] CHK001 - Is every part of a selection that a confirmation records (tracks, bars, chords, sections) listed? [Completeness, Spec §FR-001] (note: FR-001 lists tracks as a set, bar range, chords, sections)
- [x] CHK002 - Are the edit kinds a time lock allows and refuses both listed, including additions and removals? [Completeness, Spec §FR-003] (note: FR-003: velocity, pitch, articulation, controller allowed; start, length, additions, removals refused)
- [x] CHK003 - Are the finding kinds of the whole-song merge recheck named? [Completeness, Spec §Clarifications, Spec §Key Entities] (note: Clarifications Q2 and Key Entities: register collision, parallel fifths, parallel octaves, chord-fit drop)
- [x] CHK004 - Is the list of similarity-screen measures defined, with what is explicitly not on it? [Completeness, Spec §FR-007] (note: FR-007 and Clarifications Q4: screen values and reference guard values; within-song measures excluded)
- [x] CHK005 - Is each new refusal given a named code? [Completeness, Spec §Clarifications] (note: Clarifications Q5: cand.partial.selection_changed, orch.revision.screen_objective, loop's orch.auto.loop.options)

## Requirement Clarity

- [x] CHK006 - Is "the same selection" defined so that track order and a return to the confirmed selection are unambiguous? [Clarity, Spec §Edge Cases] (note: Edge Cases: order does not matter, a selection changed back is the same; FR-002 any other difference voids)
- [x] CHK007 - Is "timbre" defined in terms the song stores? [Clarity, Spec §Assumptions] (note: Assumptions: articulation and sound-control (controller) values)
- [x] CHK008 - Is "write skew" defined precisely (both sides changed since the common ancestor, neither alone has the finding)? [Clarity, Spec §FR-004] (note: FR-004 and Clarifications Q2 define write skew)
- [x] CHK009 - Is "the revision loop" pinned to the places that accept objective names? [Clarity, Spec §Assumptions] (note: Assumptions: revision specialist objectives and the autonomous loop; lab ranking excluded)

## Requirement Consistency

- [x] CHK010 - Do the clarification answers, FR-004/FR-005 and US3 agree that merge findings are approved, not newly refused? [Consistency, Spec §FR-005] (note: Clarifications Q3, FR-005 and US3 scenario 2 all say approval as today, nothing new refuses)
- [x] CHK011 - Are the refusal codes the same in Clarifications, US4 scenarios and FR-006? [Consistency] (note: Clarifications Q5, US1 s1, US4 s1/s4 and FR-002/FR-006 use the same codes)
- [x] CHK012 - Is the time lock requirement consistent with the MG-1559 rule it relies on (notes only, controller events never protected)? [Consistency, Spec §Background] (note: Background (Timing lock) and FR-003 match MG-1559: notes only, controllers never protected)

## Acceptance Criteria Quality

- [x] CHK013 - Does every success criterion give a count that a test can check? [Measurability, Spec §SC-001..SC-005] (note: SC-001..SC-004 give counts; SC-005 names the existing checks that must pass)
- [x] CHK014 - Does each AC have a planted failure the test must catch? [Measurability, Spec §Input] (note: Input: each AC carries its planted failure in brackets)

## Scenario Coverage

- [x] CHK015 - Are the alternate flows covered: an unchanged selection commits, a within-song measure is accepted, a finding already in the target is not listed? [Coverage, Spec §US1-US4] (note: US1 s3, US4 s2, US3 s3)
- [x] CHK016 - Are the song kinds stated for each guard, including the classic .mgproj roll exception until MG-3928? [Coverage, Spec §Edge Cases] (note: Edge Cases last bullet: per AC song kinds, classic .mgproj roll until MG-3928)
- [x] CHK017 - Is the autonomous loop covered as well as the revision specialist? [Coverage, Spec §US4] (note: US4 scenario 4 and FR-006)

## Edge Case Coverage

- [x] CHK018 - Are an empty lock range, a metadata-only merge and an unknown measure name addressed? [Edge Case, Spec §Edge Cases] (note: Edge Cases: empty lock range, metadata-only merge, unknown name refused as unregistered)
- [x] CHK019 - Is a selection that becomes smaller treated the same as one that becomes larger? [Edge Case, Spec §FR-002] (note: Clarifications Q1, US1 s4 (5-7) and FR-002 (larger or smaller))

## Non-Functional Requirements

- [x] CHK020 - Is it stated that every refusal writes nothing? [Non-Functional, Spec §FR-002, Spec §FR-008] (note: FR-002 (nothing written) and FR-008 (refusals write nothing))
- [x] CHK021 - Is the offline rule stated (no provider, no network) for product and tests? [Non-Functional, Spec §FR-008] (note: FR-008: offline, no provider)
- [x] CHK022 - Is unchanged behaviour stated where the rules do not apply, including the existing hash-only acceptance? [Non-Functional, Spec §FR-009] (note: FR-009 fixed during this review: the existing result-only acceptance stays for callers without a confirmation)

## Dependencies & Assumptions

- [x] CHK023 - Are the ids relied on (MG-1559, MG-745, MG-2181) and the ids not replanned (MG-3928, MG-3931..3938) named? [Dependency, Spec §Assumptions] (note: Assumptions name MG-1559, MG-745, MG-2181, MG-3928, MG-3931; Background names MG-3928/MG-3931)
- [x] CHK024 - Is the studio part (holding and clearing a confirmation) named as a split, with today's behaviour until it lands? [Dependency, Spec §Assumptions] (note: Assumptions fixed during this review: split for the studio window slot, today's behaviour until it lands)
- [x] CHK025 - Is the decision not to add the minor-second clash as a merge finding recorded with its reason? [Assumption, Spec §Assumptions] (note: Assumptions: not added, because it would change MG-745's contract and refuse more merges)

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
