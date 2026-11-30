# Percussion Composition Requirements Quality Checklist: MG-233

**Purpose**: Unit tests for the MG-233 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

## Requirement Completeness

- [x] CHK001 - Is every instrument used by the six strategies listed in the kit map with its GM key? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the documented instrument subset of each strategy derivable from its requirement? [Completeness, Spec §FR-003..FR-008]
- [x] CHK003 - Are phrase lengths, unit lengths and the handling of odd or short spans defined? [Completeness, Spec §FR-003, §FR-008, §Edge Cases]
- [x] CHK004 - Are the step grid and note duration defined for every supported metre? [Completeness, Spec §FR-002, §Edge Cases]
- [x] CHK005 - Are typed error codes and their conditions listed (span, register coverage of keys 35..81, unknown id)? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK006 - Is the source of the GM key numbers stated together with its verification limitation? [Clarity, Spec §Assumptions, §Clarifications]
- [x] CHK007 - Is "brush-inspired" defined in measurable terms (velocity ranges, rising swell, accent placement) without implying a brush kit program? [Clarity, Spec §FR-005, §Assumptions]
- [x] CHK008 - Is "orchestrated" for tom fills quantified (number of toms, height ordering)? [Clarity, Spec §FR-004]
- [x] CHK009 - Is the breakbeat base bar defined by an explicit rule and are "differences" counted unambiguously? [Clarity, Spec §FR-006, §Clarifications]
- [x] CHK010 - Is the call-to-response instrument mapping specified? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK011 - Are the kit-map keys consistent with the repository's existing drum constants for shared instruments? [Consistency, Spec §Clarifications]
- [x] CHK012 - Are "first/second half of a bar" and odd-beat definitions consistent across tom fills, boundary fills and brush accents? [Consistency, Spec §Clarifications, §FR-004, §FR-005, §FR-008]
- [x] CHK013 - Is the catalog count change (196 -> 202) consistent across artifacts? [Consistency, Spec §FR-010]

## Acceptance Criteria Quality

- [x] CHK014 - Is "correct GM note mapping" made measurable (independent table, per-strategy key sets, channel 10)? [Measurability, Spec §SC-001, §SC-003]
- [x] CHK015 - Are the named comparable existing drum strategies listed for distinctness? [Measurability, Spec §SC-002]
- [x] CHK016 - Is a seed-variety threshold given for every strategy, including the brush texture? [Measurability, Spec §SC-002, §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are 3/4 and 6/8 step counts and their effect on fills and accents addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is the case of a register that excludes some GM keys addressed as an error rather than a silent remap? [Exception Flow, Spec §FR-009]
- [x] CHK019 - Is the collision of two hits on the same key at the same step excluded? [Edge Case, Spec §FR-002]

## Non-Functional, Locks, Offline and Licence

- [x] CHK020 - Is it stated that context chords are not used or modified? [Locks, Spec §Edge Cases]
- [x] CHK021 - Are determinism and the absence of I/O or networking stated? [Offline, Spec §FR-010, plan]
- [x] CHK022 - Are provenance and the ban on sampled breaks or commercial patterns documented? [Licence, Spec §Assumptions, research.md]
- [x] CHK023 - Is the owner action to verify keys against the GM1 document recorded as outstanding rather than assumed done? [Assumption, Spec §Clarifications, research.md]

## Evidence and Regression

- [x] CHK024 - Are required evidence artefacts (red phase, Debug/Release/core logs, exit codes, test counts) enumerated? [Evidence, plan, quickstart]
- [x] CHK025 - Is preservation of the 118 baseline fingerprints, existing drum styles and MG-222..232 fixtures an explicit requirement? [Regression, Spec §FR-010, §SC-004]

## Notes

- Items left unchecked for the lead reviewer.

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan and research; spot checks of documented limits (regression-lock digest vs hand-computed oracle, heuristic preview bound, lost chord locks on decompile, canon search bound, unverified GM1 key map); all items confirmed.
