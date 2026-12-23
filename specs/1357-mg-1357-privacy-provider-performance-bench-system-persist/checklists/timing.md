# Timing Requirements Checklist: Connection set-up and time to first byte recorded apart (MG-1357)

**Purpose**: Unit tests for the measurement, persistence, privacy and plant requirements of the spec and plan
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is built.

## Measurement Definition

- [x] CHK001 - Are the start and end points of connection set-up and of time to first byte defined? [Clarity, Spec Clarifications]
- [x] CHK002 - Is it required that all three figures use one clock and keep their order (connect <= first byte <= total)? [Consistency, Spec §FR-001, §FR-005]
- [x] CHK003 - Is the key lookup excluded from every figure, consistent with MG-1356? [Consistency, Spec §FR-005, Edge Cases]
- [x] CHK004 - Is the reused-connection case given a defined value? [Edge Case, Spec Clarifications]
- [x] CHK005 - Is the multi-attempt case (failover, retry) defined as to which attempt's figures are kept? [Clarity, Spec Clarifications, Edge Cases]
- [x] CHK006 - Are the routes covered and not covered (Claude, compatible, CLI backend, mock) named? [Scope, Spec Clarifications]

## Persistence and Compatibility

- [x] CHK007 - Are the persisted field names, types and "only when measured" rule stated? [Completeness, Spec §FR-003]
- [x] CHK008 - Is it required that older audits and records without a network call stay byte-identical? [Completeness, Spec §FR-004, §SC-003]
- [x] CHK009 - Is the audit format version decision stated? [Clarity, Spec Clarifications, Assumptions]
- [x] CHK010 - Is it stated that hashes and the reproducibility manifest are unaffected? [Completeness, Spec §FR-009]
- [x] CHK011 - Is the documented optional-field list required to include the new fields? [Traceability, Spec §FR-006]
- [x] CHK012 - Is the failure-before-first-byte case (timeout) defined for both fields? [Edge Case, Spec §US2 scenario 4]

## Privacy and Offline

- [x] CHK013 - Is it stated that only numbers are added (no host, address, header or content)? [Completeness, Spec Clarifications]
- [x] CHK014 - Are the no-live-call rules of the check stated (127.0.0.1, fake keys, MG_NO_LIVE_CALLS, no resend)? [Completeness, Spec §FR-007]

## Plant and Acceptance

- [x] CHK015 - Are the planted delays quantified so the expected figures are measurable? [Measurability, Spec §US1, §SC-001, §SC-002]
- [x] CHK016 - Is a total-only route required to fail the check, matching the ledger's failure mode? [Traceability, Spec §FR-008, §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
