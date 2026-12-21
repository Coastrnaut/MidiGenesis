# Record Contract Requirements Quality Checklist: MG-1693

**Purpose**: Unit tests for the requirements of the context length field in the call identity record
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the work is done. `/speckit-implement`
reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Are both states of the context length (known, unavailable) defined with what each must carry? [Completeness, Spec §FR-001, contracts/call-identity-v2.md]
- [x] CHK002 - Is the context length rule stated for every route (local known, local unknown, cloud API, cloud CLI)? [Completeness, Spec §FR-002, §FR-003, §Clarifications]
- [x] CHK003 - Is it stated which parts of AC-7 MG-1228 already meets, with its test as evidence? [Completeness, Spec §Already met]

## Requirement Clarity

- [x] CHK004 - Is the source of a known context length named so it cannot be read as a per-call server report? [Clarity, Spec §Assumptions, §Clarifications]
- [x] CHK005 - Is "not_sent" mapped to an existing state without a rename? [Clarity, Spec §Assumptions]
- [x] CHK006 - Are the exact reason texts defined for each unavailable case? [Clarity, data-model.md]

## Schema Compatibility

- [x] CHK007 - Is the schema version change explicit, with what writers write and what readers accept? [Consistency, Spec §FR-004, contracts]
- [x] CHK008 - Is the reading of a schema 1 record defined without guessing a value? [Edge Case, Spec §FR-004]
- [x] CHK009 - Are damaged schema 2 records (missing field, bad value, bad source) defined as refused? [Edge Case, Spec §Edge Cases, contracts]

## Privacy and Constraints

- [x] CHK010 - Is it stated that the new field adds no prompt text, credential or path to the record? [Privacy, plan §Constitution Check]
- [x] CHK011 - Is the mock-only, no-live-call test setup stated? [Assumption, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK012 - Is the acceptance test named, with measurable outcomes (3 of 3 routes, 100% of schema 1 records)? [Measurability, Spec §SC-001..003]
- [x] CHK013 - Is the field comparison requirement stated for the new field? [Completeness, Spec §FR-005]

## Notes

- Reviewed by the feature agent before analyze.
