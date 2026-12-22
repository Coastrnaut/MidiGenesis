# UX Status Text Checklist: The studio screen says why the oscillator plays (MG-2300)

**Purpose**: Validate the requirements for the Play status fallback announcement before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the exact status wording on a fallback specified, including where the cause appears? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the no-fallback cases (oscillator chosen, nothing configured, FluidSynth in use) each named with their wording? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the source of the cause text defined so the studio screen and the Instrument preview agree? [Completeness, Spec §Key Entities]

## Requirement Clarity

- [x] CHK004 - Is "fell back" defined unambiguously for both explicit and automatic FluidSynth? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "studio screen" defined as a concrete place the musician sees? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK006 - Does the new wording keep the existing "original oscillator synth" opening so earlier requirements and checks stay valid? [Consistency, Spec §Clarifications]
- [x] CHK007 - Are the spec, the contract table and the data model consistent on the three status forms? [Consistency, contracts/play-status.md]

## Acceptance Criteria Quality

- [x] CHK008 - Is the planted fault (renderer name only on a fallback) stated with the outcome it must produce? [Measurability, Spec §FR-005]
- [x] CHK009 - Are the success criteria countable (scenarios checked, planted faults caught, connections, goldens)? [Measurability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are Play refusals (nothing audible, render failure) stated as unchanged? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is the handling of a very long cause text (a full path) stated? [Edge Case, Spec §Edge Cases]

## Non-Functional (Privacy and Offline)

- [x] CHK012 - Is it stated that the shown cause (which may hold a local path) stays on screen and is not logged or sent? [Privacy, Spec §FR-004]
- [x] CHK013 - Are "no network, no provider, no download" and "no audio, MIDI or golden change" stated as requirements? [Non-Functional, Spec §FR-003, §FR-004]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
