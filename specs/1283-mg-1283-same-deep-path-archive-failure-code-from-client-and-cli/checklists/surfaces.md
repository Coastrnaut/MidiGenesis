# Cross-Surface Consistency Checklist: Same deep-path archive failure code from client and CLI

**Purpose**: Unit tests for the requirements of MG-1283
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are both surfaces (client and CLI) and what each compares (code, exit, message cause) named? [Completeness, Spec §FR-003]
- [x] CHK002 Are the later steps that keep their own codes listed by name? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK003 Is "same depth" defined so the two runs are comparable? [Clarity, Spec §Clarifications]
- [x] CHK004 Is "names the cause" measurable (length, limit, folder; no permission or extraction wording)? [Clarity, Spec §FR-002, §SC-002]

## Requirement Consistency

- [x] CHK005 Is the non-Windows behaviour stated the same way in Clarifications and Assumptions? [Consistency, Spec §Assumptions]
- [x] CHK006 Is the code the same one MG-1282 defines (no second code)? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [x] CHK007 Are the success counts explicit (1 identical code, 2 of 2 messages)? [Measurability, Spec §SC-001, §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK008 Is the short-path permission failure stated to keep its own code? [Edge Case, Spec §FR-004, §Edge Cases]
- [x] CHK009 Is the client's role (adds no wording) stated so a client-side mapping is ruled out? [Coverage, Spec §Edge Cases]
- [x] CHK010 Is the unchanged MG-752 parity suite a stated criterion? [Coverage, Spec §SC-003]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
