# Safety and test-quality checklist: MG-3842

**Purpose**: Unit tests for the requirements of the scoped kit operations (no-send safety, refusals, records, scope)
**Created**: 2026-12-21
**Ownership**: `[x]` means the reviewer judged the requirement text meets the item; it is not implementation progress.

## Requirement Completeness

- [x] CHK001 Are all three operation ids named with their versions and checked against the simple-id rule? [Spec FR-001]
- [x] CHK002 Is the moment the requests are stored (before the first dispatch, in every mode) stated? [Spec FR-002]
- [x] CHK003 Is the pre-send check's place (at dispatch, on bytes read back) and its digest source defined? [Spec FR-004, Clarifications]
- [x] CHK004 Are all pre-send refusal codes listed with their triggers? [Spec FR-008, Edge Cases]
- [x] CHK005 Are all record fields of the route listed? [Spec FR-007]
- [x] CHK006 Is the repair limit (one) and the end of a cell after a second failure defined? [Spec FR-005]

## Requirement Clarity

- [x] CHK007 Are S, S-nolock, W, L, L0, base, brief, pre-send check and transport spy defined in plain words? [Spec intro]
- [x] CHK008 Is "nothing sent" measurable (spy count 0)? [Spec SC-001, SC-002]
- [x] CHK009 Is the request size limit quantified (400000 bytes default)? [Spec FR-008]

## Requirement Consistency

- [x] CHK010 Do the arm-to-digest pairs (T_S for S and S-nolock, T_W for W) agree between Clarifications and FR-004? [Consistency]
- [x] CHK011 Do the ids in Edge Cases, FR-001 and the contract agree (lowercase)? [Consistency]
- [x] CHK012 Are MG-1109's FR references consistent with its spec (FR-006..013)? [Traceability]

## Acceptance Criteria Quality

- [x] CHK013 Do SC-001..SC-004 each name a count that a test can check? [Measurability]
- [x] CHK014 Is each of the four planted out-of-scope operations of AC-1 named with its expected code? [Spec SC-002, Edge Cases]

## Scenario Coverage

- [x] CHK015 Is the second attempt of a brief (no rebuild) covered? [Spec Edge Cases]
- [x] CHK016 Is the "refused S cell never replaced" rule stated? [Spec FR-010]
- [x] CHK017 Is the ablation copy's isolation (never promoted, merged, a candidate) stated? [Spec FR-006]

## Non-Functional and Safety

- [x] CHK018 Is it stated that no test runs mode paid or reaches the paid program? [Spec FR-010]
- [x] CHK019 Is leakage of planted secrets and private paths into logs, records and manifests covered? [Spec FR-010]
- [x] CHK020 Is the unchanged bench route stated? [Spec FR-011]

## Dependencies and Assumptions

- [x] CHK021 Are the predecessor features and the oracle tool named? [Spec Assumptions]
- [x] CHK022 Is the split rule for an over-long remainder stated with what stands alone? [Clarifications Q3]
