# Export Contract Requirements Checklist: SMF product/oracle overlap compare (MG-1038)

**Purpose**: Unit tests for the requirements text of MG-1038 (overlap rule, import compare, program-change rule,
refusal offsets, planted values, byte stability)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the export overlap rule stated in one place with the shortened end, the minimum length and the unison case? [Completeness, Spec §FR-001]
- [x] CHK002 Are the report line contents (track, pitch, old end, new end, later start) specified for every rewrite? [Completeness, Spec §US1-1]
- [x] CHK003 Is the mapping between product warnings and oracle flags listed for every flag used? [Completeness, Spec §FR-003]
- [x] CHK004 Is the program-change rule specified for melodic tracks, percussion tracks and stored program controls? [Completeness, Spec §FR-004]
- [x] CHK005 Are the supported event kinds for export and import listed, with how unsupported ones are reported? [Completeness, Spec §Clarifications]
- [x] CHK006 Is the offset rule for product limit refusals specified, not only for format faults? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK007 Is "the same notes" in the import compare defined by explicit fields and units (480 PPQ, track name)? [Clarity, Spec §FR-011]
- [x] CHK008 Is the conversion of product ticks to 480 PPQ defined and the fixtures that cannot convert exactly excluded by name? [Clarity, Spec §Assumptions]
- [x] CHK009 Is "message ends with at offset N" defined with a 0-based file offset matching the oracle's rule? [Clarity, Spec §FR-007]
- [x] CHK010 Is "allowed difference" between product and oracle validity defined with where it is listed? [Clarity, Spec §FR-011]

## Requirement Consistency

- [x] CHK011 Do the overlap acceptance values (US1-1, US1-2) follow the FR-001 rule exactly? [Consistency, Spec §US1]
- [x] CHK012 Are the error codes stated as unchanged consistently between FR-007, US4 and the Assumptions? [Consistency]
- [x] CHK013 Is "no byte change" (FR-009) consistent with the reader-only product change and no new export version? [Consistency, Spec §FR-009]
- [x] CHK014 Does the program-change edge case for files without programs agree with FR-004? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK015 Are all success criteria expressed as counts or exact equality (100%, 0 unexpected)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK016 Is a planted wrong value named for every check (overlap, report, import, program, offset)? [Measurability, Spec §FR-008]
- [x] CHK017 Is the test name for the checks fixed (`export.smf_contract`)? [Traceability, Spec §FR-010]

## Scenario and Edge Case Coverage

- [x] CHK018 Are abutting notes, chained overlaps and cross-track same-pitch notes covered? [Coverage, Spec §Edge Cases]
- [x] CHK019 Are unmatched note-off and dangling note-on import scenarios covered with expected ticks? [Coverage, Spec §US2]
- [x] CHK020 Are both plain and running-status encodings covered in the import compare? [Coverage, Spec §US2-2, US2-5]
- [x] CHK021 Is the oversize chunk refusal required before any buffer of the declared size is made? [Coverage, Spec §US4-2]
- [x] CHK022 Is the round trip (export then product import) covered per track for notes, programs and controls? [Coverage, Spec §FR-006]

## Dependencies, Assumptions and Constraints

- [x] CHK023 Is the order with MG-1025 (S12) and the predecessor MG-1037 stated? [Dependency, Spec §Input, §Assumptions]
- [x] CHK024 Is the separation of product test and oracle stated as a requirement? [Constraint, Spec §FR-010]
- [x] CHK025 Are deferred choices (an export option without program changes, clip helpers) recorded with where they go? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
- Review 2026-12-09: 25/25 met after two fixes: CHK002 (FR-001 now names the report line fields) and CHK011 (US1-2
  now gives the unison values 0-1 and 2-240 from the stated order and rule).
