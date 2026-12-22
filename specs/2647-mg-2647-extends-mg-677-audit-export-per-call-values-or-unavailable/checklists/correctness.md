# Correctness and Privacy Checklist: MG-2647 part 1

**Purpose**: Requirements-quality review of per-call values or explicit unavailability in the audit export
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement written well enough; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is every added per-call key named with its allowed values? [Completeness, Spec §FR-001..FR-004, Data model]
- [x] CHK002 Is an "unknown" rule stated for every field that can be listed in `unavailable`? [Completeness, Research §R3]
- [x] CHK003 Is the fixed order of `unavailable` stated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 Is "build" defined (the build that wrote the audit, not the exporting one)? [Clarity, Research §R1]
- [x] CHK005 Is a malformed fingerprint's handling stated? [Clarity, Spec §FR-001, Edge Cases]
- [x] CHK006 Is `not_applicable` distinguished from an unknown value? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK007 Is the treatment of a null effort consistent with MG-2646 (null per call, listed as unavailable here)? [Consistency, Spec §Clarifications]
- [x] CHK008 Is the golden change stated as the single one shared with MG-2646? [Consistency, Spec §SC-003]

## Privacy

- [x] CHK009 Is redaction of copied strings and the no-content rule stated? [Privacy, Spec §FR-005, §SC-002]

## Coverage and Scope

- [x] CHK010 Is the planted fault (an unknown field left out of `unavailable`) named? [Coverage, Spec §SC-004]
- [x] CHK011 Are the not-delivered parts (rest of AC-1, AC-2..AC-6) each named in the split? [Scope, Spec §Assumptions]
