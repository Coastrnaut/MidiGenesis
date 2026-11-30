# Rhythm Grammar Requirements Quality Checklist: MG-231

**Purpose**: Unit tests for the MG-231 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

## Requirement Completeness

- [x] CHK001 - Is the onset/accent rule specified for every one of the seven strategies, for each variant value (0, 1, 2)? [Completeness, Spec §FR-003..FR-009]
- [x] CHK002 - Is the pulse length defined for every supported metre, including the 3/4 additive exception? [Completeness, Spec §FR-002, §Edge Cases]
- [x] CHK003 - Are note durations specified for each strategy (group length, one pulse, half bar, third of two bars)? [Completeness, Spec §FR-003..FR-009]
- [x] CHK004 - Are the layer pitch windows and the chord-tone source (with and without harmony) specified? [Completeness, Spec §Clarifications]
- [x] CHK005 - Are the typed error codes and their conditions listed, including parameter range rejection? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 - Are accent levels mapped to exact velocities and back (reading thresholds)? [Clarity, Spec §FR-001, §Clarifications]
- [x] CHK007 - Is "rational fixture" defined so that comparison needs no rounding? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the displacement amount constrained so that it is unambiguously off the beat (odd pulses)? [Clarity, Spec §FR-004]
- [x] CHK009 - Is "does not divide the bar" for cross-rhythm steps stated in pulse units for each metre? [Clarity, Spec §FR-008]
- [x] CHK010 - Is the seeded behaviour of each default variant bounded with a defined fallback? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK011 - Is the hemiola's thirds-of-two-bars timing consistent with the "whole pulses" rule (stated exception)? [Consistency, Spec §FR-002, §FR-007]
- [x] CHK012 - Are the layer/register conventions consistent between FR-001 and the hocket's octave-displaced layer? [Consistency, Spec §FR-001, §FR-006]
- [x] CHK013 - Is the catalog count change (183 -> 190) consistent across spec, plan and tasks? [Consistency, Spec §FR-011]

## Acceptance Criteria Quality

- [x] CHK014 - Are fixtures required for both fixed variants in all three metres? [Measurability, Spec §SC-001]
- [x] CHK015 - Are the named comparable existing strategies listed for the distinctness matrix? [Measurability, Spec §SC-003]
- [x] CHK016 - Is the seed-variety threshold for seeded variants quantified? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are odd spans addressed for the hemiola and alternating density? [Edge Case, Spec §Edge Cases, §FR-009]
- [x] CHK018 - Are minimum span and register thresholds stated? [Edge Case, Spec §FR-010]
- [x] CHK019 - Are spans not starting at bar 0 (startBar > 0) addressed for "from the span start" rules? [Gap, Spec §FR-008]

## Non-Functional, Locks, Offline and Licence

- [x] CHK020 - Is it stated that context chords (including locked chords) are only read? [Locks, Spec §Edge Cases]
- [x] CHK021 - Are determinism and the absence of I/O or networking stated for the core? [Offline, Spec §FR-011, plan]
- [x] CHK022 - Are provenance and the ban on named commercial groove templates documented? [Licence, research.md, Spec §Assumptions]
- [x] CHK023 - Is the absence of new dependencies stated? [Dependency, plan]

## Evidence and Regression

- [x] CHK024 - Are required evidence artefacts (red phase, Debug/Release/core logs, exit codes, test counts) enumerated? [Evidence, plan, quickstart]
- [x] CHK025 - Is preservation of the 118 baseline fingerprints and MG-222..230 fixtures an explicit requirement? [Regression, Spec §FR-011, §SC-004]

## Notes

- Items left unchecked for the lead reviewer.

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan and research; spot checks of documented limits (regression-lock digest vs hand-computed oracle, heuristic preview bound, lost chord locks on decompile, canon search bound, unverified GM1 key map); all items confirmed.
