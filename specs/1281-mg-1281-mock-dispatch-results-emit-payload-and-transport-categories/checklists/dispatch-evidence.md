# Dispatch Evidence Checklist: Mock dispatch results emit payload and transport categories

**Purpose**: Requirements-quality review of the dispatch result keys, their source and the offline isolation rule
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is key presence required on every mock and replay path, refusals and dry runs included? [Completeness, Spec §FR-001, US1 s2, Edge Cases]
- [x] CHK002 - Is the full category set named, with the text each entry carries? [Completeness, Spec §FR-002, contracts/dispatch-categories.md]
- [x] CHK003 - Is each calling command's declared list stated? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is the source of payload_categories defined as the request the provider receives, not the declaration? [Clarity, Spec §FR-002, US2 s3]
- [x] CHK005 - Are undeclared and absent categories defined, including the not-sent case? [Clarity, Spec §FR-004]

## Scenario Coverage

- [x] CHK006 - Is the offline-after-mock isolation scenario specified with observable outcomes (consent, attempt, counters)? [Coverage, Spec §US3, §FR-007]
- [x] CHK007 - Are planted undeclared and absent categories both specified as acceptance scenarios? [Coverage, Spec §US2]

## Non-Functional

- [x] CHK008 - Is the handling of payload text (where it goes, that no credentials are in it) stated? [Privacy, Spec §Clarifications]
- [x] CHK009 - Are the transport counters labelled with their source rather than presented as a measurement? [Honesty, Spec §FR-005, Assumptions]

## Scope

- [x] CHK010 - Is the E15 counter-key requirement's deferral stated with its reason and follow-up? [Scope, Spec §FR-006, §Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
