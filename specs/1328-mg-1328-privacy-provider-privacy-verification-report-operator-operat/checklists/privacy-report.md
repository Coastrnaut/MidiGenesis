# Privacy Report Requirements Checklist: MG-1328

**Purpose**: Unit tests for the requirements of the operator payload report (privacy, verdict honesty, read-only, older audits, plant)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is every personal-field kind the report measures listed, with its source in the song or the operator context? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the "needed" rule defined for every field kind, including the kinds that are never needed? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the split between the operator-run part (real sessions) and the agent-built part stated plainly? [Completeness, Spec §Who runs what]
- [x] CHK004 - Are the output fields of the report (per record and totals) specified? [Completeness, Contract]

## Requirement Clarity

- [x] CHK005 - Is the matching rule (whole word, case folding range, minimum length, no normalization) defined precisely? [Clarity, Spec §Clarifications, Edge Cases]
- [x] CHK006 - Are the three verdict values and when each applies defined without overlap? [Clarity, Spec §FR-004, FR-010]
- [x] CHK007 - Is "cloud payload" defined as a specific stored artifact rather than a rebuilt request? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 - Is the record classing (cloud, not cloud, mock) consistent between the edge cases, FR-005 and the contract? [Consistency]
- [x] CHK009 - Is the alias rule for role-like track names consistent with the MG-179 alias rule it cites? [Consistency, Spec §Edge Cases]

## Privacy

- [x] CHK010 - Does the spec forbid any personal value, request text, key or path in the report output? [Spec §FR-006]
- [x] CHK011 - Are the operator context values protected from shell history, echo, storage and logs? [Spec §Clarifications]
- [x] CHK012 - Is decryption of an encrypted audit explicitly excluded? [Spec §Edge Cases, FR-007]

## Verdict honesty

- [x] CHK013 - Is a report over partly unmeasurable records prevented from claiming plain "minimal"? [Spec §FR-004, Edge Cases]
- [x] CHK014 - Are mock and replay records excluded from being counted as a real provider's payload? [Spec §FR-005]

## Read-only and no send

- [x] CHK015 - Is the report required to contact no provider and write nothing to the song or the audit file? [Spec §FR-007, SC-004]
- [x] CHK016 - Is the zero-outbound requirement measurable in the success criteria? [Measurability, Spec §SC-004]

## Older audits

- [x] CHK017 - Is the behavior for format-1 audits and records without kept request text defined? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Is the behavior for a song whose tracks have empty or very short names defined? [Edge Case, Spec §Edge Cases]

## Test plant and acceptance

- [x] CHK019 - Is the failing plant described concretely enough to build (what the planted rule misses and what detection means)? [Spec §User Story 2, FR-009]
- [x] CHK020 - Does the test name in the spec match the ledger acceptance text (`backlog.cap_0042.ac01_measure_unneeded_personal_data_cloud`)? [Traceability]
- [x] CHK021 - Is each success criterion traceable to an FR and an acceptance scenario? [Traceability, Spec §Traceability]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
