# Guards Requirements Quality Checklist: Song workspace guards, part 2 (MG-2182)

**Purpose**: Unit tests for the requirements of the four guards (confirmation scope, timing lock, merge recheck, screen
objectives) before tasks and implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.
Defaults (no interaction): depth standard, audience reviewer, focus on the four guards plus the cross-cutting rules.

## Requirement Completeness

- [ ] CHK001 - Is every part of a selection that a confirmation records (tracks, bars, chords, sections) listed? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the edit kinds a time lock allows and refuses both listed, including additions and removals? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are the finding kinds of the whole-song merge recheck named? [Completeness, Spec §Clarifications, Spec §Key Entities]
- [ ] CHK004 - Is the list of similarity-screen measures defined, with what is explicitly not on it? [Completeness, Spec §FR-007]
- [ ] CHK005 - Is each new refusal given a named code? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK006 - Is "the same selection" defined so that track order and a return to the confirmed selection are unambiguous? [Clarity, Spec §Edge Cases]
- [ ] CHK007 - Is "timbre" defined in terms the song stores? [Clarity, Spec §Assumptions]
- [ ] CHK008 - Is "write skew" defined precisely (both sides changed since the common ancestor, neither alone has the finding)? [Clarity, Spec §FR-004]
- [ ] CHK009 - Is "the revision loop" pinned to the places that accept objective names? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK010 - Do the clarification answers, FR-004/FR-005 and US3 agree that merge findings are approved, not newly refused? [Consistency, Spec §FR-005]
- [ ] CHK011 - Are the refusal codes the same in Clarifications, US4 scenarios and FR-006? [Consistency]
- [ ] CHK012 - Is the time lock requirement consistent with the MG-1559 rule it relies on (notes only, controller events never protected)? [Consistency, Spec §Background]

## Acceptance Criteria Quality

- [ ] CHK013 - Does every success criterion give a count that a test can check? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK014 - Does each AC have a planted failure the test must catch? [Measurability, Spec §Input]

## Scenario Coverage

- [ ] CHK015 - Are the alternate flows covered: an unchanged selection commits, a within-song measure is accepted, a finding already in the target is not listed? [Coverage, Spec §US1-US4]
- [ ] CHK016 - Are the song kinds stated for each guard, including the classic .mgproj roll exception until MG-3928? [Coverage, Spec §Edge Cases]
- [ ] CHK017 - Is the autonomous loop covered as well as the revision specialist? [Coverage, Spec §US4]

## Edge Case Coverage

- [ ] CHK018 - Are an empty lock range, a metadata-only merge and an unknown measure name addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 - Is a selection that becomes smaller treated the same as one that becomes larger? [Edge Case, Spec §FR-002]

## Non-Functional Requirements

- [ ] CHK020 - Is it stated that every refusal writes nothing? [Non-Functional, Spec §FR-002, Spec §FR-008]
- [ ] CHK021 - Is the offline rule stated (no provider, no network) for product and tests? [Non-Functional, Spec §FR-008]
- [ ] CHK022 - Is unchanged behaviour stated where the rules do not apply, including the existing hash-only acceptance? [Non-Functional, Spec §FR-009]

## Dependencies & Assumptions

- [ ] CHK023 - Are the ids relied on (MG-1559, MG-745, MG-2181) and the ids not replanned (MG-3928, MG-3931..3938) named? [Dependency, Spec §Assumptions]
- [ ] CHK024 - Is the studio part (holding and clearing a confirmation) named as a split, with today's behaviour until it lands? [Dependency, Spec §Assumptions]
- [ ] CHK025 - Is the decision not to add the minor-second clash as a merge finding recorded with its reason? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
