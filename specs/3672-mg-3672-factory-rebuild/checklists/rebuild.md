# Requirements Quality Checklist: rebuild and decisions (MG-3672)

**Purpose**: Review the requirement quality of the rebuild preconditions, event content, builder naming, refusals and the decision log.
**Created**: 2026-12-17
**Ownership**: `[x]` means the reviewer judged the requirement text satisfactory, not that code is done.

## Requirement Completeness

- [x] CHK001 Are all rebuild preconditions stated (builder, chain, chart and MIDI hashes, absent MIDI)? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK002 Is the rebuild event's content fully listed (files, builder, chart hash, dialect, changed, warnings)? [Completeness, Spec §FR-005]
- [x] CHK003 Are the decision log's file name, anchor and fields defined? [Completeness, Spec §FR-006, §Clarifications]

## Requirement Clarity

- [x] CHK004 Is "named builder version" defined so a record can never claim a builder that did not run? [Clarity, Spec §FR-002]
- [x] CHK005 Is the unchanged-output case defined (no rewrite, event still written)? [Clarity, Spec §Clarifications, §US1]
- [x] CHK006 Is "nothing written" on refusal stated for every refusal? [Clarity, Spec §FR-003, §FR-004, §SC-002]

## Requirement Consistency

- [x] CHK007 Are refusal codes consistent between the FRs, the stories and the contract? [Consistency]
- [x] CHK008 Is the scope boundary with delivery copies and indexes (MG-3658) consistent between Clarifications and Assumptions? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Can SC-001 be verified by hashing the rebuilt file against the event? [Measurability, Spec §SC-001]
- [x] CHK010 Can SC-002's "byte-identical" be checked objectively? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK011 Are the empty-reason, path-rule, first-build and chart-warning cases addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Are edited, deleted and reordered decision lines addressed? [Coverage, Spec §US3]
- [x] CHK013 Is the secret rule applied to decision values? [Coverage, Spec §FR-006, §US3]

## Non-Functional and Dependencies

- [x] CHK014 Is offline operation (no provider, no network) stated? [Non-Functional, Spec §FR-008]
- [x] CHK015 Is the dependency on MG-3659's record and checker stated? [Dependency, Spec §Input]
- [x] CHK016 Is the builder determinism assumption stated? [Assumption, Spec §Assumptions]
