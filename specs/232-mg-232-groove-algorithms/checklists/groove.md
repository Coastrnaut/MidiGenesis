# Groove Algorithms Requirements Quality Checklist: MG-232

**Purpose**: Unit tests for the MG-232 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

## Requirement Completeness

- [x] CHK001 - Is the transformation rule specified for each of the six approaches, including what stays unchanged (pitch, duration, velocity, timing)? [Completeness, Spec §FR-003..FR-008]
- [x] CHK002 - Is the reference pattern fully defined (layers, pitches, durations, velocities) from the context alone? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK003 - Is the timing bound defined as an exact formula in ticks for every amount? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the typed error codes and conditions listed, including amount validation at both the interface and the registry? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK005 - Is "zero amount identity" defined as note-for-note equality (start, duration, pitch, velocity)? [Clarity, Spec §FR-002, §SC-001]
- [x] CHK006 - Is "correlated" quantified (series model and acceptance threshold)? [Clarity, Spec §FR-004, §Clarifications]
- [x] CHK007 - Is "off-beat" defined for 3/4 and 6/8 in pulse terms? [Clarity, Spec §Edge Cases]
- [x] CHK008 - Is the ghost-note definition (velocity band, position, duration, pitch) unambiguous? [Clarity, Spec §FR-008]
- [x] CHK009 - Is the swing "curve" shape (ramp from zero to the bound) specified exactly per bar? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK010 - Are clamping at the span start and the push-pull alternation stated consistently? [Consistency, Spec §FR-006, §Edge Cases, §Clarifications]
- [x] CHK011 - Is the bound consistent with the reference durations so layers cannot overlap? [Consistency, Spec §FR-001, §FR-002]
- [x] CHK012 - Is the catalog count change (190 -> 196) consistent across artifacts? [Consistency, Spec §FR-011]

## Acceptance Criteria Quality

- [x] CHK013 - Are the amounts, seeds and contexts for the bounded-timing criterion enumerated? [Measurability, Spec §SC-002]
- [x] CHK014 - Are signature properties defined so that they can be evaluated on notes without the reference? [Measurability, Spec §SC-003, §Clarifications]
- [x] CHK015 - Are the named comparable existing strategies listed? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK016 - Is behaviour for arbitrary (off-grid) input notes to the interface specified? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the one-bar or two-bar span behaviour of the swing ramp addressed (division by bars - 1)? [Edge Case, Spec §FR-007, §FR-010]
- [x] CHK018 - Is the ghost-note variety fallback specified when random draws give identical bars? [Exception Flow, Spec §FR-008]

## Non-Functional, Locks, Offline and Licence

- [x] CHK019 - Is it stated that context chords (including locked chords) are only read? [Locks, Spec §Edge Cases]
- [x] CHK020 - Are determinism and the absence of I/O or networking stated for the core? [Offline, Spec §FR-011, plan]
- [x] CHK021 - Are provenance, the ban on named commercial groove templates and the absence of perceptual claims documented? [Licence, Spec §Assumptions, research.md]
- [x] CHK023 - Is it stated that existing groove/humanise functions remain unchanged? [Regression, Spec §Assumptions]

## Evidence and Regression

- [x] CHK024 - Are required evidence artefacts (red phase, Debug/Release/core logs, exit codes, test counts) enumerated? [Evidence, plan, quickstart]
- [x] CHK025 - Is preservation of the 118 baseline fingerprints and MG-222..231 fixtures an explicit requirement? [Regression, Spec §FR-011, §SC-004]

## Notes

- Items left unchecked for the lead reviewer.

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan and research; spot checks of documented limits (regression-lock digest vs hand-computed oracle, heuristic preview bound, lost chord locks on decompile, canon search bound, unverified GM1 key map); all items confirmed.
