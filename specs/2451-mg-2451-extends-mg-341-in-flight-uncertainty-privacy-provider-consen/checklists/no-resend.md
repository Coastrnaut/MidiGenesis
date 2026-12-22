# No-Resend and Uncertainty Requirements Quality Checklist: MG-2451

**Purpose**: Unit tests for the requirements of MG-2451 (three persisted states, no resend, restored-connection note, retry child)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met.

## Requirement Completeness

- [x] CHK001 - Are the three persisted states named with their choices and explanations? [Completeness, Spec §FR-001, US1]
- [x] CHK002 - Is "reopen" defined so that persistence (not in-memory state) is what is proven? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is the exact note text, with singular and plural, defined? [Completeness, Spec §FR-003, §Edge Cases]
- [x] CHK004 - Is the refusal of a second retry defined with its code and message? [Completeness, Spec §FR-006]

## Requirement Clarity and Consistency

- [x] CHK005 - Is it clear which requests the note counts (unknown and response incomplete, not never sent)? [Clarity, Spec §Clarifications, §Edge Cases]
- [x] CHK006 - Do US2 and FR-004 agree that a restored connection reads connected, never connecting? [Consistency]
- [x] CHK007 - Is the 0-count text required to stay byte-identical, in both FR-003 and SC-004? [Consistency]

## Scenario Coverage

- [x] CHK008 - Are repeated recovery and listing (idempotence) covered? [Coverage, Spec §FR-002, §Edge Cases]
- [x] CHK009 - Is the stale connecting path covered beside the restored one? [Coverage, Spec US2-2]
- [x] CHK010 - Is "one test per state" required rather than one combined assertion? [Coverage, Spec §SC-001]

## Non-Functional

- [x] CHK011 - Are no-resend and no-provider-switch rules stated for every connection transition? [Security, Spec §FR-005]
- [x] CHK012 - Are planted faults named so the tests are shown to fail when the rule breaks? [Measurability, Spec §SC-005]
- [x] CHK013 - Is the out-of-scope remainder of AC-1 listed so no claim covers it? [Assumption, Spec §Out of scope]

## Notes

- Reviewed right after generation, before /speckit-analyze: 13/13 met after one spec fix (CHK003: the edge case and
  US2 now quote the exact note text of FR-003).
