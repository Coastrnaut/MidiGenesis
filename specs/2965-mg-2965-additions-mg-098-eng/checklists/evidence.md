# Render Evidence Requirements Quality Checklist: MG-2965

**Purpose**: Unit tests for the requirements of the render evidence report and the AC-1 proof table
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met.

## Requirement Completeness

- [ ] CHK001 - Are all fields of the report (backend, SoundFont record, two fingerprints, reproducible, reason) specified? [Completeness, Spec §FR-001..FR-003]
- [ ] CHK002 - Is each AC-1 part and each name item given a proving test in the proof table? [Completeness, Spec §FR-008, research R3]
- [ ] CHK003 - Is the JSON form's key order and schema id stated? [Completeness, Spec §FR-005, contracts/render-evidence.md]

## Requirement Clarity

- [ ] CHK004 - Are the bytes that are hashed defined so that the fingerprint is the same on every platform? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is "reproducible" defined as an exact rule (equal hash and equal frame count)? [Clarity, data-model.md]
- [ ] CHK006 - Is the reason text for a not-reproducible report given word for word? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK007 - Is the backend name in the report the same name recorded with renders (nameFor), consistently across spec and contract? [Consistency, Spec §FR-002]
- [ ] CHK008 - Do the planted differing renders in the clarifications match the acceptance scenarios? [Consistency]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Are the failure path (render error) and the oscillator path (no SoundFont) covered by acceptance scenarios? [Coverage, Spec §US1]
- [ ] CHK010 - Are an empty song and renders of different length addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional and Constraints

- [ ] CHK011 - Is the Qt-free, no-file, no-network constraint stated for the report? [Spec §FR-006]
- [ ] CHK012 - Is it stated that no real FluidSynth or SoundFont is used by the tests? [Assumption, Spec §Assumptions]
- [ ] CHK013 - Is byte-identity of existing outputs stated and verifiable? [Measurability, Spec §FR-009, SC-004]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
