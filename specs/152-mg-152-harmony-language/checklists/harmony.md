# Harmony Language Requirements Quality Checklist: MG-152

**Purpose**: Reviewer-owned "unit tests for requirements" for the MG-152 harmony language (intent preservation under transposition and mixed meter, lock invariants, constraints, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. `/speckit-implement` reads but never sets these markers.

## Requirement Completeness

- [x] CHK001 - Are all six expressive elements (roman numerals, absolute chords, voicings, cadence goals, modulations, locked segments) each covered by at least one functional requirement? [Completeness, Spec §FR-001..FR-004]
- [x] CHK002 - Is the placement of a harmony on the plan timeline (sections, cycling, plans without sections) fully specified? [Completeness, Spec §Edge Cases]
- [x] CHK003 - Are the JSON shapes of every new harmony field documented, including omission rules? [Completeness, Spec §Clarifications]
- [x] CHK004 - Is the outcome of writing a harmony into a composition specified for both the refused and the accepted case? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is "preserve intent" under transposition defined item by item (what moves, what stays)? [Clarity, Spec §FR-007]
- [x] CHK006 - Is "lock boundary" defined in measurable terms (ticks of bar starts/ends on the plan timeline)? [Clarity, Spec §SC-002]
- [x] CHK007 - Is the counting basis of LOCK/CADENCE/MODULATE bar numbers unambiguous (harmony-relative, expanded)? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is "changing a locked chord" defined precisely enough to decide every case? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is the default voicing and the meaning of each voicing name specified? [Clarity, Gap]

## Requirement Consistency

- [x] CHK010 - Are the new text keywords consistent with the existing lexical contract (no existing valid document changes meaning)? [Consistency, Spec §FR-009]
- [x] CHK011 - Do cadence-goal requirements agree with the existing theory library's cadence classification? [Consistency, Spec §FR-006]
- [x] CHK012 - Is the key-in-force rule consistent between resolution (FR-004) and transposition (FR-007)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 - Can SC-001 be measured objectively for every interval -11..+11 and every fixture? [Measurability, Spec §SC-001]
- [x] CHK014 - Are fixture oracles required to be independent of the implementation (hand-computed)? [Measurability, Spec §Clarifications]
- [x] CHK015 - Is "byte-identical composition after refusal" stated as the measurable criterion for lock enforcement? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are error paths specified for roman numerals without a key, unknown suffixes, out-of-range bars, duplicate modulations and inexact bar splits? [Coverage, Spec §FR-005]
- [x] CHK017 - Are pickup bars, meter changes inside a harmony and harmonies longer than a section addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is behaviour defined for overlapping lock ranges and secondary/borrowed chords? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is transposition of a modulation target and of slash-chord basses specified? [Coverage, Spec §FR-007]

## Non-Functional, Constraints and Dependencies

- [x] CHK020 - Is the offline/no-I/O constraint stated for all harmony behaviour, with no network path introduced? [Non-Functional, Spec §FR-010]
- [x] CHK021 - Is the core-only (no GUI toolkit) build requirement stated and covered by evidence? [Constraint, Spec §FR-010]
- [x] CHK022 - Are dependencies limited to existing in-repo modules, with no new third-party library or licence impact? [Dependency, Plan §Technical Context]
- [x] CHK023 - Are fixtures documented as original material (no copied songs, no artist imitation)? [License, Plan §Constitution Check]
- [x] CHK024 - Is preservation of historical MGL fixtures and canonical JSON an explicit requirement? [Regression, Spec §FR-009]
- [x] CHK025 - Is the required evidence (red-phase log, Debug/Release/core gate logs with test counts) named? [Evidence, Gap]

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan, research and the MGL contract (sections 7-9); spot checks of explicit-only migration vs the MG-147 versioning rule, compile-time channel-exhaustion refusal, the justified same-pitch overlap refusal (FR-005) and transactional lock refusals; all items confirmed.
