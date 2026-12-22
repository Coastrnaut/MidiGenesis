# Export Requirements Quality Checklist: Bundle renderer entry (MG-3483)

**Purpose**: Unit tests for the requirements of the manifest renderer entry and its bundle check
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 - Are all five values of the renderer entry named with their exact field names? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the condition under which the entry is written (a backend that plays a SoundFont) stated, and its absence otherwise? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK003 - Are the check's failure conditions listed for both a missing entry and a disagreeing entry? [Completeness, Spec §FR-005, §FR-006]
- [x] CHK004 - Is the error code of every check failure named? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "both versions" defined as specific, distinct versions? [Clarity, Spec §Assumptions]
- [x] CHK006 - Is the SoundFont version's text form (major.minor with two-digit minor) and the fallback value specified? [Clarity, Spec §FR-001, §FR-002]
- [x] CHK007 - Is the source of the renderer name defined so that entry and record agree? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 - Is the MG-3522 record left unchanged consistently across FR-008, the clarifications and the plan? [Consistency, Spec §FR-008]
- [x] CHK009 - Is the treatment of older SoundFont bundles (now refused) consistent between Assumptions, Clarifications and FR-005? [Consistency]

## Byte Identity and Determinism

- [x] CHK010 - Is byte identity of oscillator and no-sound bundles stated as a requirement with a measurable outcome? [Measurability, Spec §FR-003, §SC-004]
- [x] CHK011 - Is the entry required to be deterministic (no time stamp, stable bytes on repeat export)? [Completeness, Spec §FR-004, §SC-002]
- [x] CHK012 - Is the product version's exclusion from the byte-identical manifest justified? [Assumption, Spec §Assumptions]

## Planted Faults and Acceptance

- [x] CHK013 - Are the planted faults (entry removed, entry naming another SoundFont) enumerated with their expected outcome? [Acceptance Criteria, Spec §SC-003]
- [x] CHK014 - Is the "other SoundFont gives another entry" outcome measurable? [Measurability, Spec §SC-002]
- [x] CHK015 - Is a false-refusal criterion (unchanged bundle passes) stated? [Coverage, Spec §SC-003]

## Edge Cases, Privacy and Dependencies

- [x] CHK016 - Are unreadable SoundFont headers and unparsable records covered? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is it stated that no folder path from the person's machine is written and that the renderer version is length-bounded? [Privacy, Spec §FR-004, §Edge Cases]
- [x] CHK018 - Is the "no new dependency, no real FluidSynth or SoundFont in tests" constraint stated as a requirement? [Dependency, Spec §FR-009]
- [x] CHK019 - Are the behaviours for folders without a manifest and manifests of another kind stated? [Coverage, Spec §FR-007]

## Notes

- Reviewed after generation (CLAUDE.md: review every item before analyze).
