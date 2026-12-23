# Service Requirements Checklist: MG-2435

**Purpose**: Requirements quality for the workspace service residual checks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation is done.

## Requirement Clarity

- [x] CHK001 - Is each refusal named by one exact code, with no either/or wording? [Clarity, Spec §FR-005, §FR-006]
- [x] CHK002 - Is the set of mutation entries checked for locks listed exhaustively, with the non-refused entries named? [Completeness, Spec §FR-006, §Clarifications]
- [x] CHK003 - Is "part-approval parity" defined by what is compared (score bytes, revision kind) and between which two entries? [Clarity, Spec §FR-002]
- [x] CHK004 - Is "canonical path" given a checkable meaning, given there is no path accessor? [Ambiguity, Spec §FR-004]

## Scenario Coverage

- [x] CHK005 - Are the copied-folder independence directions (copy to original and original to copy) both stated? [Coverage, Spec §FR-003]
- [x] CHK006 - Is the platform-dependent `/tmp` row's expected result defined on every platform? [Coverage, Spec §Assumptions]
- [x] CHK007 - Is the dispatcher order required for every pair and every source, with the handler-not-run condition? [Coverage, Spec §FR-008]
- [x] CHK008 - Is the case where link creation is not permitted on the test machine addressed? [Edge Case, Gap]

## Consistency and Constraints

- [x] CHK009 - Is it stated that gated MG-322 and MG-392 tests are not edited and that product changes happen only on a finding? [Consistency, Spec §SC-004, §Assumptions]
- [x] CHK010 - Is stored-project replay (no schema or stored field change) a requirement? [Spec §FR-009]
