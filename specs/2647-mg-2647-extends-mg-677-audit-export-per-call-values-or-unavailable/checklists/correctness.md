# Correctness and Privacy Checklist: MG-2647 part 1

**Purpose**: Requirements-quality review of per-call values or explicit unavailability in the audit export
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement written well enough; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is every added per-call key named with its allowed values? [Completeness, Spec §FR-001..FR-004, Data model]
- [ ] CHK002 Is an "unknown" rule stated for every field that can be listed in `unavailable`? [Completeness, Research §R3]
- [ ] CHK003 Is the fixed order of `unavailable` stated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is "build" defined (the build that wrote the audit, not the exporting one)? [Clarity, Research §R1]
- [ ] CHK005 Is a malformed fingerprint's handling stated? [Clarity, Spec §FR-001, Edge Cases]
- [ ] CHK006 Is `not_applicable` distinguished from an unknown value? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK007 Is the treatment of a null effort consistent with MG-2646 (null per call, listed as unavailable here)? [Consistency, Spec §Clarifications]
- [ ] CHK008 Is the golden change stated as the single one shared with MG-2646? [Consistency, Spec §SC-003]

## Privacy

- [ ] CHK009 Is redaction of copied strings and the no-content rule stated? [Privacy, Spec §FR-005, §SC-002]

## Coverage and Scope

- [ ] CHK010 Is the planted fault (an unknown field left out of `unavailable`) named? [Coverage, Spec §SC-004]
- [ ] CHK011 Are the not-delivered parts (rest of AC-1, AC-2..AC-6) each named in the split? [Scope, Spec §Assumptions]
