# Records Honesty Checklist: MG-3313 usage unknown, not zero

**Purpose**: Unit tests for the requirements of the usage fields of the fullsong request rows
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all three usage cases (reported counts, reported zero, not reported) specified with their exact row values? [Completeness, Spec §FR-002, Contract]
- [x] CHK002 Is the default of a request record built without a usage report stated? [Completeness, Spec §FR-003]
- [x] CHK003 Is the half-report case (one count only) given an explicit outcome? [Edge Case, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 Is "usage unknown" defined by a concrete field value rather than prose? [Clarity, Spec §FR-002]
- [x] CHK005 Is it stated whether unknown counts are null or left out? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK006 Is the flag name consistent with the existing provider-side flag and the other records that already keep unknown usage? [Consistency, Spec §Assumptions, Research]
- [x] CHK007 Do the spec and the contract agree on which files change (only `wire.jsonl`)? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK008 Is the planted negative (zero written for an unknown request) named with the test that must refuse it? [Measurability, Spec §FR-005, SC-002]
- [x] CHK009 Is byte stability of the other record files measurable by an existing comparison? [Measurability, Spec §SC-003]

## Dependencies & Assumptions

- [x] CHK010 Are the readers of `wire.jsonl` listed and their handling of null stated? [Assumption, Research]
- [x] CHK011 Is it stated that no provider or real model is used and old run folders are not rewritten? [Assumption, Spec §Edge Cases]

## Notes

- Review 2026-12-21: all 11 met. CHK009 failed first (no byte comparison named); SC-003 and FR-004 now name a
  reported/unreported byte comparison of every other file.

- `/speckit-implement` reads checklist state but does not change markers.
